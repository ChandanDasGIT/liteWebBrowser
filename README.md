# LiteWeb

LiteWeb is a fast, private web browser for Linux, built with C++20 and Qt 6 (Qt Quick and
Qt WebEngine). It blocks ads and trackers out of the box, offers a lightweight reading mode for slow
connections, and keeps every piece of your data on your own computer.

## Features

**Browsing**
- Tab strip or vertical tabs (a sidebar that can collapse to icons and expand on hover)
- Pinned and muted tabs, drag to reorder, reopen closed tabs, session restore
- Find in page, zoom, downloads, sign-in pop-ups
- Dark and light themes; websites can follow the browser's theme or always be shown dark

**Privacy**
- Shields: ad and tracker blocking (brave/adblock-rust with EasyList, EasyPrivacy and uBlock
  lists), per-site on/off and element hiding
- Lite mode: *Medium* turns off animations, heavy effects and media while keeping the layout;
  *Text only* shows plain, readable text. JavaScript keeps working in both.
- App lock: an optional password asked for at every start

**Your things**
- Bookmarks: bookmarks bar or sidebar panel, bookmark manager with folders and search, drag and
  drop, import and export of the standard bookmarks HTML file (from Firefox, Chrome and others)
- History by day, with search, removal and an automatic age limit
- Saved passwords, encrypted with a key kept in your system keyring
- Site shortcuts on the new tab page

**Extras**
- Open in mpv: play video pages and links in mpv (through yt-dlp)
- User scripts with Greasemonkey-style headers and the common `GM_*` / `GM.*` functions
  (see [User scripts](#user-scripts))

## Requirements

LiteWeb runs on Linux. The installer handles the packages on **Fedora** and **Arch Linux**; on other
distributions, install the equivalents yourself.

| Needed for | Required | Fedora package | Arch package |
|---|---|---|---|
| Qt 6.8 or newer: Quick, Quick Controls, WebEngine, WebChannel, Network, D-Bus | yes | `qt6-qtwebengine-devel` `qt6-qtdeclarative-devel` `qt6-qtbase-devel` | `qt6-webengine` `qt6-declarative` |
| nlohmann-json | yes | `json-devel` | `nlohmann-json` |
| CMake and Ninja | yes | `cmake` `ninja-build` | `cmake` `ninja` |
| C++20 compiler | yes | `gcc-c++` | `base-devel` (provides `gcc`) |
| Rust and cargo, for the ad blocker | optional | `rust` `cargo` | `rust` |
| mpv and yt-dlp, for "Open in mpv" | optional | `mpv` `yt-dlp` | `mpv` `yt-dlp` |
| A system keyring, for saved passwords | optional | `gnome-keyring` (or KWallet on KDE) | `gnome-keyring` (or KWallet on KDE) |
| `secret-tool`, used by the uninstaller | optional | `libsecret` | `libsecret` |

Without Rust, LiteWeb still builds and runs, with the ad blocker turned off. Without a keyring,
LiteWeb does not save passwords.

## Installing

Download or clone the repository, open a terminal in its folder and run:

```sh
./install.sh
```

The installer:

1. checks for the packages above and installs only the missing ones (it asks for your password
   only for this step);
2. builds an optimised release version of LiteWeb;
3. installs `liteweb`, its menu entry and its icon under `~/.local`.

Run it as your normal user, not with `sudo`. Afterwards, start LiteWeb from your application menu
or by typing `liteweb`. If `~/.local/bin` is not in your `PATH`, the installer tells you so; the
menu entry works either way.

**Options**

```sh
./install.sh --skip-deps            # do not check or install packages
PREFIX=/usr/local ./install.sh      # install for every user on the computer (uses sudo to copy files)
```

To update LiteWeb, get the new version and run `./install.sh` again. Your settings and data are
kept.

### Installing the dependencies yourself

If you prefer to install the packages before running the installer (then use
`./install.sh --skip-deps`):

**Fedora**

```sh
sudo dnf install qt6-qtwebengine-devel qt6-qtdeclarative-devel qt6-qtbase-devel json-devel \
    cmake ninja-build gcc-c++ rust cargo mpv yt-dlp
```

**Arch Linux**

```sh
sudo pacman -S --needed base-devel qt6-webengine qt6-declarative nlohmann-json \
    cmake ninja rust mpv yt-dlp
```

Leave out `rust` / `cargo`, `mpv` or `yt-dlp` if you do not want the ad blocker or the mpv
feature.

## Uninstalling

```sh
./uninstall.sh
```

This removes the program, its menu entry and its icon. It then asks whether to delete your LiteWeb
data as well (settings, tabs, bookmarks, history, saved passwords and the passwords' key in the
keyring); the answer defaults to **no**, so your data is kept unless you type `y`.

If you installed for every user, uninstall the same way:

```sh
PREFIX=/usr/local ./uninstall.sh
```

## Building from source

For development, build without installing:

```sh
cmake --preset default
cmake --build build
./build/liteweb
```

The first build also compiles the ad blocker, which takes a few minutes; later builds reuse it.

## User scripts

Open **⋮ → User scripts** (or `browser://scripts`) to write scripts in LiteWeb, or put `.js` files
in the scripts folder (**Open folder** on the same page). Scripts use the familiar header:

```js
// ==UserScript==
// @name        Example
// @match       https://example.com/*
// @grant       GM_addStyle
// ==/UserScript==

GM_addStyle('body { font-size: 18px; }');
```

Supported header keys: `@match`, `@include` (globs or regular expressions), `@exclude`, `@run-at`,
`@noframes`, `@inject-into content`, `@require`, `@grant` and `@connect`.

Supported functions, as `GM_name` and `GM.name`: `xmlHttpRequest`, `addStyle`, `addElement`, `log`,
`info`, `getValue`, `setValue`, `deleteValue`, `listValues` (and their plural forms),
`setClipboard` and `openInTab`.

- Scripts that use `@grant` run separately from the page, so websites cannot reach these functions.
- `xmlHttpRequest` reaches only the page's own site and the hosts listed with `@connect`
  (`@connect *` allows any host).
- `@require` files are downloaded once and kept.
- The Scripts page shows each script's last error with its line number.

Browser extensions (Chrome or Firefox add-ons) are not supported: the Qt WebEngine version LiteWeb
uses does not offer the extension features that add-ons such as script managers need.

## Where your data is kept

| What | Where |
|---|---|
| Settings | `~/.config/LiteWeb/LiteWeb/settings.json` |
| Tabs, bookmarks, history, shortcuts, saved passwords, user scripts, cookies, filter lists | `~/.local/share/LiteWeb/LiteWeb/` |
| Web cache | `~/.cache/LiteWeb/LiteWeb/` |
| Key for saved passwords | your system keyring, as "LiteWeb Safe Storage" |
| Downloads | your Downloads folder |

## Security notes

- **Saved passwords** are encrypted with a key stored in your system keyring (gnome-keyring or
  KWallet), not next to the passwords.
- **App lock** keeps people at your computer out of the browser. Only a salted PBKDF2-SHA256 hash of
  the lock password is stored. The lock does not encrypt your files. If you forget the password,
  "Forgot password?" resets LiteWeb, which deletes all of its data.

## Project layout

LiteWeb is split into three layers that share one folder structure, so any part can be followed by
name from the interface down to the logic:

- `frontend/`: the interface, in QML only
- `wrapper/`: Qt classes that connect the interface to the logic
- `backend/`: the logic, in plain C++20 without Qt
- `dependencies/adblockRust/`: a small C interface over brave/adblock-rust, built with cargo
- `dependencies/ublockScriptlets/`: uBlock Origin's scriptlet sources (GPL-3.0), built into the
  program; newer releases are downloaded by the app
- `resources/`: files built into the program

For example, `frontend/topBar/UrlBar.qml` → `wrapper/topBar/urlBarWrap.h` →
`backend/topBar/urlbar.h`. Code shared by several parts lives in a `common/` folder at that level.

## License

LiteWeb is free software, released under the [GNU General Public License v3.0](LICENSE).
