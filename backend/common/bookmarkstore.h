#pragma once

#include <string>
#include <string_view>
#include <vector>

// The bookmarks: a tree of folders and bookmarks under one root folder (id 0), kept in
// bookmarks.json in the data folder. The root's first child is always the "Bookmarks bar" folder,
// whose contents the bookmarks bar shows; it cannot be renamed, moved or deleted.
// The url bar's star, the bookmarks bar and the bookmark manager share it.
class BookmarkStore {
public:
    static constexpr int kRootId = 0;

    struct Node {
        int id = 0;
        bool folder = false;
        std::string title;
        std::string url;          // bookmarks only
        long long added = 0;      // seconds since 1970
        std::vector<Node> children;   // folders only
        bool bar = false;         // the "Bookmarks bar" folder
    };

    BookmarkStore() { ensureBar(); }

    // Missing or broken files leave an empty tree (with its empty bar folder).
    void load(const std::string& path);
    bool save(const std::string& path) const;

    const Node& root() const noexcept { return m_root; }
    int barId() const noexcept { return m_root.children.front().id; }
    bool isBar(int id) const noexcept { return id == barId(); }
    // The folder a bookmark was last added to (the star offers it first); the bar at first.
    int lastFolder() const;
    // Remembers a folder as just used: it becomes lastFolder() and leads recentFolders().
    void setLastFolder(int id);
    // Up to kRecentFolders folders used last, newest first (only ones that still exist).
    static constexpr int kRecentFolders = 5;
    std::vector<int> recentFolders() const;
    // The short folder list the edit boxes offer: the bar, the root ("Other bookmarks"), the recent
    // folders and current (the folder an item is in now), without excluded and anything inside it
    // (a folder being moved). Other folders are picked from the whole tree.
    std::vector<int> shortFolderList(int current, int excluded) const;
    // Whether move(id, parent) would be allowed (for showing where a drag may drop).
    bool canMove(int id, int parent) const;
    // Whether a node is inside folder (or is it).
    bool isInside(int id, int folder) const;

    // Drag and drop: dragged dropped before (0), inside (1, a folder: at its end) or after (2) target.
    enum class Drop { Before = 0, Inside = 1, After = 2 };
    bool canDrop(int dragged, int target, Drop where) const;
    bool drop(int dragged, int target, Drop where);
    const Node* find(int id) const;
    // -1 for the root or an unknown id.
    int parentOf(int id) const;
    // The position among its parent's children, -1 if unknown.
    int indexOf(int id) const;
    // "Bookmarks / Work / Docs" for a folder.
    std::string folderPath(int id) const;
    // Every folder, the bar first, then the root and the rest in tree order.
    std::vector<int> folderIds() const;

    // A negative index adds at the end. Each returns the new id, or -1 if the parent is not a folder.
    int addBookmark(int parent, std::string title, std::string url, long long added, int index = -1);
    int addFolder(int parent, std::string title, long long added, int index = -1);
    // Copies a whole tree (an import) into the parent as a new folder. Returns its id, or -1.
    int addTree(int parent, const Node& tree);

    // An imported file, as browsers do it: the items of its bookmarks bar folder (marked bar) go on the
    // bar (straight onto an empty bar, else in a folder named barFolderTitle on the bar); the rest
    // becomes a folder named importedTitle at the top. Counts the bookmarks each way.
    struct Imported {
        int toBar = 0;
        int toFolder = 0;
    };
    Imported import(Node tree, const std::string& importedTitle, const std::string& barFolderTitle, long long now);

    // Once per bookmarks file: imports made before the above kept the other browser's bookmarks bar
    // as a folder ("Imported <date>" / "Bookmarks bar"); its items go on the bar the same way. Firefox's
    // "place:" links those imports brought along are removed. Returns how many bookmarks moved.
    int moveOldImportedBars(const std::string& barFolderTitle, long long now);

    bool remove(int id);
    bool setTitle(int id, std::string title);
    bool setUrl(int id, std::string url);
    // Moves into another folder (or within its own); never into itself or its own subfolders.
    // Nothing goes in front of the bar folder.
    // index is the slot in the parent counted before the move (as a drop position is); -1 is the end.
    bool move(int id, int parent, int index = -1);

    // The first bookmark with exactly this address, -1 if none.
    int findUrl(std::string_view url) const;
    // Bookmarks whose title or address contains the text, ignoring case, in tree order.
    std::vector<int> search(std::string_view text) const;
    // Folders whose name contains the text, ignoring case, in tree order (the bar first).
    std::vector<int> searchFolders(std::string_view text) const;
    int bookmarkCount() const;
    // Whether any bookmark points at a page of this host ("example.com"; "www." ignored).
    bool hasHost(std::string_view host) const;
    // The file name a site's icon is kept under ("example.com.png"); empty for an address without a
    // plain host name.
    static std::string iconFileName(std::string_view url);
    // Web and file pages can be bookmarked; the new tab page and the browser's own pages cannot.
    static bool isBookmarkable(std::string_view url);

private:
    // Where a drop lands: {parent, index counted before the move}, or {-1, -1}.
    std::pair<int, int> dropPlace(int dragged, int target, Drop where) const;
    void ensureBar();
    Node* findMutable(int id);
    Node* parentMutable(int id);
    void renumber(Node& node);

    Node m_root{kRootId, true, "Bookmarks", {}, 0, {}};
    int m_nextId = 1;
    std::vector<int> m_recent;             // newest first
    bool m_oldImportsMoved = false;     // moveOldImportedBars ran on this file

    // Puts a folder's items on the bar by the rule above; returns the bookmarks placed.
    int placeOnBar(const Node& items, const std::string& barFolderTitle, long long now);
};
