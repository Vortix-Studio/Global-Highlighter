# Global Highlighter

[![Build and Test](https://github.com/Vortix-Studio/Global-Highlighter/actions/workflows/build.yml/badge.svg)](https://github.com/Vortix-Studio/Global-Highlighter/actions/workflows/build.yml)

<p align="center">
  <img src="icon.png" alt="antiX Sidebar" width="360">
</p>


A system-wide text highlighter for Linux (X11 + AT-SPI2), with a browser extension included.


## Installation (Desktop App)

- Installation script:

- ```bash
  ./tools/uninstall.sh
  ```

## Usage (Desktop App)

- Launch the app. Its icon appears in the system tray. If no compositor is running, the app automatically starts `picom -b`.
- Select text in any supported application, such as `gedit`, LibreOffice, or Firefox.
- Ctrl+Alt+1…8: Highlight the selection using Yellow, Green, Turquoise, Orange, Pink, Purple, Red, or Blue.
- Ctrl+Alt+0: Remove all highlights.
- Shift+Backspace: Delete the most recently highlighted block and its associated text.
- Right-click the tray icon to open the quick menu, with color options, clear highlights, Options (customizable shortcuts and Light / Dark themes), and Quit.

## Browser Extension (`browser-extension/`)

Works with Firefox and Chromium-based browsers on both X11 and Wayland.

- Highlights text in rich-text fields (`contenteditable`) directly in the DOM, keeping highlights attached to words while scrolling.
- Includes a quick-access popup and an Options page with customizable shortcuts and Light / Dark themes.

## Requirements and Limitations (Desktop App)

- Requires an X11 session. On Wayland, the desktop app works only with XWayland windows. For browsers, use the extension in `browser-extension/`.
- Requires an active compositor. If needed, `picom` is started automatically when the app launches.
- Requires `at-spi2-core` to be running and an accessible toolkit, such as GTK3/GTK4, Qt, LibreOffice, or Firefox.

```bash
./tools/install.sh
```

Build manually:

```bash
./build.sh && ./build/global-highlighter
```

Debian / antiX / Ubuntu package (`.deb`):

```bash
sudo apt install ./build/global-highlighter_1.0.0_amd64.deb
```

Arch Linux (`pacman`):

```bash
cd arch && makepkg -si
```
Arch package (`.xz`)
```bash
sudo pacman -U global-highlighter-1.0.0-1-aarch64.pkg.tar.xz
```
