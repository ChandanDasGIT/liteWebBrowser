#pragma once

#include "common/bookmarkstore.h"

#include <optional>
#include <string>
#include <string_view>

// The bookmarks HTML file every browser exports and imports (Chrome, Firefox, Brave, Edge, Safari):
//   <DT><H3>Folder</H3>
//   <DL><p>
//       <DT><A HREF="https://example.com/" ADD_DATE="1700000000">Example</A>
//   </DL><p>
namespace bookmarkhtml {

// The whole tree as a bookmarks file.
std::string write(const BookmarkStore::Node& root);

// The bookmarks and folders of a file, inside one folder (titled by the caller). The folder the file
// marks as its browser's bookmarks bar comes back with bar set.
// Empty if the text holds no bookmarks at all.
std::optional<BookmarkStore::Node> read(std::string_view html);

} // namespace bookmarkhtml
