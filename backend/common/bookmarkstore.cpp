#include "bookmarkstore.h"

#include "common/persistence/textfile.h"
#include "common/url/urlutils.h"

#include <algorithm>
#include <cctype>
#include <functional>
#include <optional>
#include <nlohmann/json.hpp>

namespace {

nlohmann::json toJson(const BookmarkStore::Node& node)
{
    nlohmann::json json{{"id", node.id}, {"title", node.title}, {"added", node.added}};
    if (node.bar) json["bar"] = true;
    if (node.folder) {
        json["type"] = "folder";
        nlohmann::json children = nlohmann::json::array();
        for (const auto& child : node.children) children.push_back(toJson(child));
        json["children"] = std::move(children);
    } else {
        json["type"] = "url";
        json["url"] = node.url;
    }
    return json;
}

void fromJson(const nlohmann::json& json, BookmarkStore::Node& node)
{
    if (json.contains("title") && json["title"].is_string()) node.title = json["title"].get<std::string>();
    if (json.contains("added") && json["added"].is_number_integer()) node.added = json["added"].get<long long>();
    if (!json.contains("children") || !json["children"].is_array()) return;
    for (const auto& entry : json["children"]) {
        if (!entry.is_object() || !entry.contains("type") || !entry["type"].is_string()) continue;
        BookmarkStore::Node child;
        child.folder = entry["type"] == "folder";
        child.bar = child.folder && entry.contains("bar") && entry["bar"].is_boolean() && entry["bar"].get<bool>();
        if (!child.folder) {
            if (!entry.contains("url") || !entry["url"].is_string()) continue;
            child.url = entry["url"].get<std::string>();
        }
        fromJson(entry, child);
        node.children.push_back(std::move(child));
    }
}

std::string lower(std::string_view text)
{
    std::string out(text);
    std::transform(out.begin(), out.end(), out.begin(), [](unsigned char c) { return char(std::tolower(c)); });
    return out;
}

const BookmarkStore::Node* findIn(const BookmarkStore::Node& node, int id)
{
    if (node.id == id) return &node;
    for (const auto& child : node.children)
        if (const auto* found = findIn(child, id)) return found;
    return nullptr;
}

const BookmarkStore::Node* parentIn(const BookmarkStore::Node& node, int id)
{
    for (const auto& child : node.children) {
        if (child.id == id) return &node;
        if (const auto* found = parentIn(child, id)) return found;
    }
    return nullptr;
}

} // namespace

// ---------------------------------------------------------------- file

void BookmarkStore::load(const std::string& path)
{
    m_root = Node{kRootId, true, "Bookmarks", {}, 0, {}, false};
    m_nextId = 1;
    m_recent.clear();
    const auto text = textfile::read(path);
    const nlohmann::json json = text ? nlohmann::json::parse(*text, nullptr, false) : nlohmann::json();
    if (json.is_object() && json.contains("root") && json["root"].is_object()) {
        fromJson(json["root"], m_root);
        m_root.title = "Bookmarks";
        // Ids are handed out again on every load, so a hand-edited file can never clash.
        for (auto& child : m_root.children) renumber(child);
    }
    ensureBar();
    m_oldImportsMoved = json.is_object() && json.contains("oldImportsMoved") && json["oldImportsMoved"].is_boolean()
        && json["oldImportsMoved"].get<bool>();
    // Recent folders are kept as their paths of positions from the root, since ids change per load.
    // (Files from before kept only "lastFolder".)
    const auto folderAt = [&](const nlohmann::json& steps) -> int {
        if (!steps.is_array()) return -1;
        const Node* node = &m_root;
        for (const auto& step : steps) {
            if (!step.is_number_integer()) return -1;
            const int index = step.get<int>();
            if (index < 0 || index >= int(node->children.size())) return -1;
            node = &node->children[std::size_t(index)];
        }
        return node->folder ? node->id : -1;
    };
    if (json.is_object() && json.contains("recentFolders") && json["recentFolders"].is_array()) {
        for (const auto& steps : json["recentFolders"]) {
            const int id = folderAt(steps);
            if (id >= 0 && std::find(m_recent.begin(), m_recent.end(), id) == m_recent.end()) m_recent.push_back(id);
        }
    } else if (json.is_object() && json.contains("lastFolder")) {
        const int id = folderAt(json["lastFolder"]);
        if (id >= 0) m_recent.push_back(id);
    }
    if (int(m_recent.size()) > kRecentFolders) m_recent.resize(kRecentFolders);
}

void BookmarkStore::ensureBar()
{
    // Exactly one bar folder, first under the root: an older file (or none) gets an empty one.
    auto& top = m_root.children;
    auto bar = std::find_if(top.begin(), top.end(), [](const Node& n) { return n.bar; });
    if (bar != top.end())
        for (auto it = std::next(bar); it != top.end(); ++it) it->bar = false;
    if (bar == top.end()) {
        top.insert(top.begin(), Node{m_nextId++, true, "Bookmarks bar", {}, 0, {}, true});
    } else if (bar != top.begin()) {
        Node moved = std::move(*bar);
        top.erase(bar);
        top.insert(top.begin(), std::move(moved));
    }
    top.front().title = "Bookmarks bar";
}

std::vector<int> BookmarkStore::recentFolders() const
{
    std::vector<int> ids;
    for (int id : m_recent) {
        const Node* node = find(id);
        if (node && node->folder) ids.push_back(id);
    }
    return ids;
}

std::vector<int> BookmarkStore::shortFolderList(int current, int excluded) const
{
    std::vector<int> ids;
    const auto add = [&](int id) {
        const Node* node = find(id);
        if (!node || !node->folder) return;
        if (excluded >= 0 && isInside(id, excluded)) return;
        if (std::find(ids.begin(), ids.end(), id) == ids.end()) ids.push_back(id);
    };
    add(barId());
    add(kRootId);
    for (int id : recentFolders()) add(id);
    add(current);
    return ids;
}

bool BookmarkStore::isInside(int id, int folder) const
{
    for (int current = id; current >= 0; current = parentOf(current))
        if (current == folder) return true;
    return false;
}

bool BookmarkStore::canMove(int id, int parent) const
{
    if (id == kRootId || isBar(id)) return false;
    const Node* node = find(id);
    const Node* target = find(parent);
    if (!node || !target || !target->folder) return false;
    return !isInside(parent, id);
}

std::pair<int, int> BookmarkStore::dropPlace(int dragged, int target, Drop where) const
{
    const Node* node = find(target);
    if (!node || dragged == target || target == kRootId) return {-1, -1};
    if (where == Drop::Inside) {
        if (!node->folder) return {-1, -1};
        return canMove(dragged, target) ? std::pair{target, -1} : std::pair{-1, -1};
    }
    const int parent = parentOf(target);
    const int index = indexOf(target) + (where == Drop::After ? 1 : 0);
    if (parent == kRootId && index == 0) return {-1, -1};      // nothing above the bar folder
    return canMove(dragged, parent) ? std::pair{parent, index} : std::pair{-1, -1};
}

bool BookmarkStore::canDrop(int dragged, int target, Drop where) const
{
    return dropPlace(dragged, target, where).first >= 0;
}

bool BookmarkStore::drop(int dragged, int target, Drop where)
{
    const auto [parent, index] = dropPlace(dragged, target, where);
    return parent >= 0 && move(dragged, parent, index);
}

int BookmarkStore::lastFolder() const
{
    const auto recent = recentFolders();
    return recent.empty() ? barId() : recent.front();
}

void BookmarkStore::setLastFolder(int id)
{
    const Node* node = find(id);
    if (!node || !node->folder) return;
    std::erase(m_recent, id);
    m_recent.insert(m_recent.begin(), id);
    if (int(m_recent.size()) > kRecentFolders) m_recent.resize(kRecentFolders);
}

bool BookmarkStore::save(const std::string& path) const
{
    nlohmann::json json{{"version", 1}, {"root", toJson(m_root)}};
    // Each recent folder's positions from the root.
    nlohmann::json recent = nlohmann::json::array();
    for (int folder : recentFolders()) {
        std::vector<int> steps;
        for (int id = folder; id != kRootId && id >= 0; id = parentOf(id)) steps.insert(steps.begin(), indexOf(id));
        recent.push_back(steps);
    }
    json["recentFolders"] = recent;
    if (m_oldImportsMoved) json["oldImportsMoved"] = true;
    return textfile::writeAtomic(path, json.dump(1) + "\n");
}

void BookmarkStore::renumber(Node& node)
{
    node.id = m_nextId++;
    for (auto& child : node.children) renumber(child);
}

// ---------------------------------------------------------------- reading

const BookmarkStore::Node* BookmarkStore::find(int id) const
{
    return findIn(m_root, id);
}

BookmarkStore::Node* BookmarkStore::findMutable(int id)
{
    return const_cast<Node*>(findIn(m_root, id));
}

BookmarkStore::Node* BookmarkStore::parentMutable(int id)
{
    return const_cast<Node*>(parentIn(m_root, id));
}

int BookmarkStore::parentOf(int id) const
{
    const Node* parent = parentIn(m_root, id);
    return parent ? parent->id : -1;
}

int BookmarkStore::indexOf(int id) const
{
    const Node* parent = parentIn(m_root, id);
    if (!parent) return -1;
    for (std::size_t i = 0; i < parent->children.size(); ++i)
        if (parent->children[i].id == id) return int(i);
    return -1;
}

std::string BookmarkStore::folderPath(int id) const
{
    std::vector<std::string> names;
    for (int current = id; current >= 0; current = parentOf(current)) {
        const Node* node = find(current);
        if (!node) break;
        names.push_back(node->title);
        if (current == kRootId) break;
    }
    std::string path;
    for (auto it = names.rbegin(); it != names.rend(); ++it) {
        if (!path.empty()) path += " / ";
        path += *it;
    }
    return path;
}

std::vector<int> BookmarkStore::folderIds() const
{
    std::vector<int> ids;
    std::function<void(const Node&)> walk = [&](const Node& node) {
        if (!node.folder) return;
        ids.push_back(node.id);
        for (const auto& child : node.children) walk(child);
    };
    walk(m_root.children.front());          // the bar and its folders
    ids.push_back(kRootId);
    for (std::size_t i = 1; i < m_root.children.size(); ++i) walk(m_root.children[i]);
    return ids;
}

int BookmarkStore::findUrl(std::string_view url) const
{
    int found = -1;
    std::function<bool(const Node&)> walk = [&](const Node& node) {
        if (!node.folder && node.url == url) {
            found = node.id;
            return true;
        }
        for (const auto& child : node.children)
            if (walk(child)) return true;
        return false;
    };
    if (!url.empty()) walk(m_root);
    return found;
}

std::vector<int> BookmarkStore::search(std::string_view text) const
{
    std::vector<int> ids;
    const std::string needle = lower(text);
    std::function<void(const Node&)> walk = [&](const Node& node) {
        if (!node.folder && (lower(node.title).find(needle) != std::string::npos
                             || lower(node.url).find(needle) != std::string::npos))
            ids.push_back(node.id);
        for (const auto& child : node.children) walk(child);
    };
    walk(m_root);
    return ids;
}

std::vector<int> BookmarkStore::searchFolders(std::string_view text) const
{
    const std::string needle = lower(text);
    std::vector<int> ids;
    for (int id : folderIds()) {
        if (id == kRootId) continue;
        if (lower(find(id)->title).find(needle) != std::string::npos) ids.push_back(id);
    }
    return ids;
}

int BookmarkStore::bookmarkCount() const
{
    int count = 0;
    std::function<void(const Node&)> walk = [&](const Node& node) {
        if (!node.folder) ++count;
        for (const auto& child : node.children) walk(child);
    };
    walk(m_root);
    return count;
}

bool BookmarkStore::hasHost(std::string_view host) const
{
    if (host.empty()) return false;
    bool found = false;
    std::function<void(const Node&)> walk = [&](const Node& node) {
        if (found) return;
        if (!node.folder && urlutils::hostOf(node.url) == host) found = true;
        for (const auto& child : node.children) walk(child);
    };
    walk(m_root);
    return found;
}

std::string BookmarkStore::iconFileName(std::string_view url)
{
    const std::string host = urlutils::hostOf(url);
    const bool plain = !host.empty() && std::all_of(host.begin(), host.end(), [](unsigned char c) {
        return std::isalnum(c) || c == '.' || c == '-';
    });
    return plain ? host + ".png" : std::string();
}

bool BookmarkStore::isBookmarkable(std::string_view url)
{
    return url.starts_with("http://") || url.starts_with("https://") || url.starts_with("file://");
}

// ---------------------------------------------------------------- changing

int BookmarkStore::addBookmark(int parent, std::string title, std::string url, long long added, int index)
{
    Node* folder = findMutable(parent);
    if (!folder || !folder->folder) return -1;
    if (parent == kRootId && index == 0) index = 1;     // the bar stays first
    Node node{m_nextId++, false, std::move(title), std::move(url), added, {}, false};
    const int id = node.id;
    const auto at = index < 0 || index > int(folder->children.size()) ? folder->children.end()
                                                                         : folder->children.begin() + index;
    folder->children.insert(at, std::move(node));
    return id;
}

int BookmarkStore::addFolder(int parent, std::string title, long long added, int index)
{
    Node* folder = findMutable(parent);
    if (!folder || !folder->folder) return -1;
    if (parent == kRootId && index == 0) index = 1;     // the bar stays first
    Node node{m_nextId++, true, std::move(title), {}, added, {}, false};
    const int id = node.id;
    const auto at = index < 0 || index > int(folder->children.size()) ? folder->children.end()
                                                                         : folder->children.begin() + index;
    folder->children.insert(at, std::move(node));
    return id;
}

int BookmarkStore::addTree(int parent, const Node& tree)
{
    Node* folder = findMutable(parent);
    if (!folder || !folder->folder) return -1;
    Node copy = tree;
    copy.folder = true;
    // Only the store's own bar folder is the bar.
    std::function<void(Node&)> unmark = [&](Node& node) {
        node.bar = false;
        for (auto& child : node.children) unmark(child);
    };
    unmark(copy);
    renumber(copy);
    const int id = copy.id;
    folder->children.push_back(std::move(copy));
    return id;
}

namespace {

int bookmarksIn(const BookmarkStore::Node& node)
{
    int count = node.folder ? 0 : 1;
    for (const auto& child : node.children) count += bookmarksIn(child);
    return count;
}

// Takes the first folder marked bar out of a tree.
std::optional<BookmarkStore::Node> takeBarFolder(BookmarkStore::Node& node)
{
    for (auto it = node.children.begin(); it != node.children.end(); ++it) {
        if (it->folder && it->bar) {
            BookmarkStore::Node found = std::move(*it);
            node.children.erase(it);
            return found;
        }
        if (auto found = takeBarFolder(*it)) return found;
    }
    return std::nullopt;
}

void clearBarMarks(BookmarkStore::Node& node)
{
    node.bar = false;
    for (auto& child : node.children) clearBarMarks(child);
}

} // namespace

int BookmarkStore::placeOnBar(const Node& items, const std::string& barFolderTitle, long long now)
{
    if (items.children.empty()) return 0;
    Node& bar = m_root.children.front();
    std::vector<Node> copies = items.children;
    for (auto& copy : copies) {
        clearBarMarks(copy);
        renumber(copy);
    }
    if (bar.children.empty()) {
        for (auto& copy : copies) bar.children.push_back(std::move(copy));
    } else {
        Node folder{m_nextId++, true, barFolderTitle, {}, now, std::move(copies), false};
        bar.children.push_back(std::move(folder));
    }
    return bookmarksIn(items);
}

BookmarkStore::Imported BookmarkStore::import(Node tree, const std::string& importedTitle, const std::string& barFolderTitle,
                                              long long now)
{
    Imported result;
    if (auto barFolder = takeBarFolder(tree)) result.toBar = placeOnBar(*barFolder, barFolderTitle, now);
    clearBarMarks(tree);
    result.toFolder = bookmarksIn(tree);
    if (result.toFolder > 0) {
        tree.folder = true;
        tree.title = importedTitle;
        tree.added = now;
        addTree(kRootId, tree);
    }
    return result;
}

int BookmarkStore::moveOldImportedBars(const std::string& barFolderTitle, long long now)
{
    if (m_oldImportsMoved) return 0;
    m_oldImportsMoved = true;
    std::function<void(Node&)> dropPlaces = [&](Node& node) {
        std::erase_if(node.children, [](const Node& n) { return !n.folder && n.url.starts_with("place:"); });
        for (auto& child : node.children) dropPlaces(child);
    };
    dropPlaces(m_root);
    static const std::vector<std::string> barNames = {"Bookmarks bar", "Bookmarks Bar", "Bookmarks Toolbar",
                                                      "Bookmarks toolbar", "Favorites bar", "Favourites bar"};
    int moved = 0;
    auto& top = m_root.children;
    for (std::size_t i = 1; i < top.size(); ++i) {
        Node& imported = top[i];
        if (!imported.folder || !imported.title.starts_with("Imported ")) continue;
        auto& inside = imported.children;
        const auto it = std::find_if(inside.begin(), inside.end(), [](const Node& n) {
            return n.folder && std::find(barNames.begin(), barNames.end(), n.title) != barNames.end();
        });
        if (it == inside.end()) continue;
        const Node barFolder = std::move(*it);
        inside.erase(it);
        moved += placeOnBar(barFolder, barFolderTitle, now);
    }
    // An imported folder left empty goes.
    std::erase_if(top, [](const Node& n) { return !n.bar && n.folder && n.title.starts_with("Imported ") && n.children.empty(); });
    return moved;
}

bool BookmarkStore::remove(int id)
{
    if (isBar(id)) return false;
    Node* parent = parentMutable(id);
    if (!parent) return false;
    auto& list = parent->children;
    list.erase(std::remove_if(list.begin(), list.end(), [id](const Node& node) { return node.id == id; }), list.end());
    return true;
}

bool BookmarkStore::setTitle(int id, std::string title)
{
    Node* node = findMutable(id);
    if (!node || id == kRootId || isBar(id) || node->title == title) return false;
    node->title = std::move(title);
    return true;
}

bool BookmarkStore::setUrl(int id, std::string url)
{
    Node* node = findMutable(id);
    if (!node || node->folder || node->url == url) return false;
    node->url = std::move(url);
    return true;
}

bool BookmarkStore::move(int id, int parent, int index)
{
    if (id == kRootId || isBar(id)) return false;
    if (parent == kRootId && index == 0) index = 1;     // the bar stays first
    const Node* node = find(id);
    const Node* target = find(parent);
    if (!node || !target || !target->folder) return false;
    if (findIn(*node, parent)) return false;          // into itself or one of its own folders

    Node* oldParent = parentMutable(id);
    auto& oldList = oldParent->children;
    const auto it = std::find_if(oldList.begin(), oldList.end(), [id](const Node& n) { return n.id == id; });
    const int oldIndex = int(it - oldList.begin());
    Node moved = std::move(*it);
    oldList.erase(it);
    // Within the same folder the later slots moved up by one when it left.
    if (oldParent->id == parent && index > oldIndex) --index;

    Node* newParent = findMutable(parent);
    auto& list = newParent->children;
    const auto at = index < 0 || index > int(list.size()) ? list.end() : list.begin() + index;
    list.insert(at, std::move(moved));
    return true;
}
