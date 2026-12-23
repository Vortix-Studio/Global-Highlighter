#!/usr/bin/env bash
set -e
BASE="$(cd "$(dirname "$0")/.." && pwd)"
BIN_DIR="$HOME/.local/bin"
APP_DIR="$HOME/.local/share/applications"
AUTO_DIR="$HOME/.config/autostart"

if ! pkg-config --exists gtk+-3.0 atspi-2 x11 xtst 2>/dev/null; then
    echo "Installo le dipendenze di compilazione (serve sudo)..."
    sudo apt update
    sudo apt install -y build-essential pkg-config \
        libgtk-3-dev libatspi2.0-dev libx11-dev libxtst-dev at-spi2-core
fi

bash "$BASE/build.sh"

mkdir -p "$BIN_DIR" "$APP_DIR" "$AUTO_DIR"
install -m 755 "$BASE/build/global-highlighter" "$BIN_DIR/global-highlighter"

cat > "$APP_DIR/global-highlighter.desktop" <<EOF
[Desktop Entry]
Type=Application
Name=Global Highlighter
Comment=Highlight word groups in any application
Exec=$BIN_DIR/global-highlighter
Terminal=false
Categories=Utility;
EOF

cp "$APP_DIR/global-highlighter.desktop" "$AUTO_DIR/global-highlighter.desktop"

echo "Installato in $BIN_DIR/global-highlighter"
echo "Avvio: global-highlighter  (oppure dal menu, o automatico al login)"
