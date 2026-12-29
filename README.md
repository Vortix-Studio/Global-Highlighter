# Global Highlighter

[![Build and Test](https://github.com/Vortix-Studio/Global-Highlighter/actions/workflows/build.yml/badge.svg)](https://github.com/Vortix-Studio/Global-Highlighter/actions/workflows/build.yml) ![License](https://img.shields.io/github/license/Vortix-Studio/Global-Highlighter) ![Latest Release](https://img.shields.io/github/v/release/Vortix-Studio/Global-Highlighter
)

<p align="center">
  <img src="icon.png" alt="Global Highlighter" width="128">
</p>

A global word highlighter for **Linux (X11 + AT-SPI2)** written in **C++17 / GTK3**, paired with a **Manifest V3 Browser Extension** for Firefox and Chromium-based browsers.

| Component | Description |
|---|---|
| 🖍 Desktop App | Transparent X11 overlay that tracks selected text via AT-SPI2 and follows scrolling/window movement |
| 🌐 Browser Extension | Highlights and deletes text in `contenteditable` areas directly in the DOM (works on X11 & Wayland) |
| ⌨️ Custom Shortcuts | Interactive shortcut capture in **Options** for both the desktop app and the browser extension |
| 🎨 Light & Dark Theme | Built-in Light and Dark themes for the tray menu, Options dialog, extension popup, and options page |

## Main Features

- **8 Highlight Colors:** Yellow, Green, Turquoise, Orange, Pink, Purple, Red, and Blue (`Ctrl+Alt+1`…`8`).
- **Dynamic Word Tracking:** Recomputes character bounding boxes via AT-SPI2 so highlights stick to the words when scrolling or moving windows.
- **Per-Window Visibility:** Tracks `_NET_ACTIVE_WINDOW` and automatically hides highlights when switching to another application.
- **Clear & Delete:**
  - `Ctrl+Alt+0`: Clears all highlights while keeping the text.
  - `Shift+BackSpace`: Removes only the last created highlight along with its text content.
- **System Tray Menu:** Right-click the tray icon for quick color selection, clearing, **Options**, and **Quit**.
- **Automatic Compositor:** Automatically launches `picom -b` on startup if no compositor is active.

## Installation (Desktop App)

- **Debian / antiX / Ubuntu (`.deb`):**
  ```bash
  sudo apt install ./build/global-highlighter_1.0.0_amd64.deb
  ```
- **Arch Linux (`pacman`):**
  ```bash
  sudo pacman -U global-highlighter-1.0.0-aarch64.pkg.tar.xz
  ```
  *(Or build from source with `cd arch && makepkg -si`)*
- **Install script (user local):**
  ```bash
  ./tools/install.sh
  ```
- **Manual build & run:**
  ```bash
  ./build.sh && ./build/global-highlighter
  ```
- **Uninstall:**
  ```bash
  ./tools/uninstall.sh
  ```

## Browser Extension (`browser-extension/`)

Works on **Firefox** and **Chromium-based browsers** (Chrome, Brave, and Edge) on both X11 and Wayland.

### Install

- **Firefox:** Install [Global Highlighter from Firefox Add-ons](https://addons.mozilla.org/en-US/firefox/addon/global-highlighter/).
- **Chrome / Chromium / Brave / Edge:** Open `chrome://extensions` (or the browser’s equivalent), enable **Developer mode**, select **Load unpacked**, and choose `browser-extension/`.

### Temporary development install

- **Firefox:** Open `about:debugging` → **This Firefox** → **Load Temporary Add-on**, then select `browser-extension/manifest.json`.
- **Chrome / Chromium / Brave / Edge:** Open `chrome://extensions` → enable **Developer mode** → **Load unpacked** → select `browser-extension/`.

## Repository Structure

- `build.sh` — C++17 build script (`g++`) compiling `src/*.cpp` into `build/global-highlighter`.
- `src/` — Desktop application source code:
  - `src/main.cpp` — Entry point: starts `picom -b` if needed, initializes AT-SPI2, UI, and GTK main loop.
  - `src/state.hpp` — Shared data structures (`Mark`, `App`), shortcut state, and module declarations.
  - `src/atspi_text.cpp` — AT-SPI2 focused text lookup, dynamic character rectangle calculation, and text deletion.
  - `src/overlay_ui.cpp` — Transparent click-through overlay, system tray icon, context menu, Options dialog, and Light/Dark CSS theme.
  - `src/kbd_x11.cpp` — Global X11 hotkey listener using `XGrabKey`.
- `browser-extension/` — WebExtension (Manifest V3):
  - `browser-extension/manifest.json` — Extension metadata, permissions (`storage`), icons, and keyboard commands.
  - `browser-extension/background.js` — Background script handling extension commands.
  - `browser-extension/content.js` — Page script for highlighting, clearing, and deleting the last `<mark>` with `Shift+Backspace`.
  - `browser-extension/popup.html` & `popup.js` — Toolbar popup menu with Light/Dark theme support.
  - `browser-extension/options.html` & `options.js` — Options page with interactive shortcut capture boxes and Light/Dark theme selector.
  - `browser-extension/icons/` — PNG icons (`48`, `96`, `128`) shared by the extension and desktop tray.
- `tools/` — Helper scripts (`install.sh`, `uninstall.sh`).
- `debian/` — Debian/antiX packaging files (`control`, `changelog`, `rules`, `copyright`, `source/`).
- `arch/PKGBUILD` — Arch Linux `makepkg` recipe (`x86_64` and `aarch64`).
- `CODE_OF_CONDUCT.md`, `CONTRIBUTING.md`, `SECURITY.md` — Community, contribution, and security guidelines.

## Requirements & Limits (Desktop App)

- **X11 session** (on Wayland, use the browser extension for browsers; the desktop app only sees XWayland windows).
- **Active compositor** (`picom -b` is launched automatically if needed).
- **`at-spi2-core`** and accessible toolkits (GTK3/GTK4, Qt, LibreOffice, Firefox).
