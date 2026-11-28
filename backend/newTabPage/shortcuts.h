#pragma once

#include <string>
#include <string_view>
#include <vector>

// The site tiles on the new tab page, in the order shown, kept in shortcuts.json in the data folder.
class Shortcuts {
public:
    struct Shortcut {
        std::string title;
        std::string url;
        std::string iconFile;     // the site's icon, saved when one of its pages was open (a file name)
    };
    static constexpr int kMax = 12;

    // Missing or broken files leave no shortcuts.
    void load(const std::string& path);
    bool save(const std::string& path) const;

    const std::vector<Shortcut>& list() const noexcept { return m_list; }
    bool full() const noexcept { return int(m_list.size()) >= kMax; }

    // Each returns false when nothing changed: no valid address, the list is full, a bad index.
    // An empty title takes the site's name from the address.
    bool add(std::string_view title, std::string_view address);
    bool edit(int index, std::string_view title, std::string_view address);
    bool remove(int index);
    bool move(int from, int to);
    // Whether a page belongs to a shortcut's site (same host; file pages: same address).
    bool hasSite(std::string_view pageUrl) const;
    // A page of a shortcut's site showed this icon (saved as this file): every shortcut of that site keeps it.
    bool setIcon(std::string_view pageUrl, std::string_view iconFile);
    // The file name the icon of a page's site is saved under: "example.com.png", or a hash.
    static std::string iconFileName(std::string_view pageUrl);

    // A typed address as saved: "example.com" -> "https://example.com". Empty if it is no address.
    static std::string normalize(std::string_view address);
    // The tile's letter when the site has no icon: the title's first character, upper case.
    static std::string letter(std::string_view title);

private:
    static bool sameSite(const Shortcut& shortcut, std::string_view pageUrl);
    static Shortcut make(std::string_view title, const std::string& url);

    std::vector<Shortcut> m_list;
};
