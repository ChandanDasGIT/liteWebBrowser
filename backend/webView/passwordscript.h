#pragma once

#include <functional>
#include <string>
#include <string_view>

// The page scripts behind saved passwords. They run in the browser's own script world, so the page's
// scripts cannot see them.
namespace passwordscript {

// Watches the page's login forms. When one is sent (submit, its button, Enter in the password field),
// it writes token + {"username": .., "password": ..} to the console, where the web view picks it up.
std::string capture(std::string_view token);
// The capture script, or "" when no password is offered for saving: the setting is off, the window
// is private, or there is no keyring (asked last, only when it matters).
std::string captureFor(bool offerPasswords, bool privateWindow, const std::function<bool()>& keyringAvailable,
                       std::string_view token);

// Fills the first visible password field and its user name field, if they are empty.
std::string fill(std::string_view username, std::string_view password);

} // namespace passwordscript
