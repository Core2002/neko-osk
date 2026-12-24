#!/usr/bin/env bash
# Remove the user-level Neko OSK installation.
set -euo pipefail

BIN_DIR="${XDG_BIN_HOME:-$HOME/.local/bin}"
DATA_DIR="${XDG_DATA_HOME:-$HOME/.local/share}"
CONFIG_DIR="${XDG_CONFIG_HOME:-$HOME/.config}"

if [ "$(id -u)" -eq 0 ]; then
    echo "请不要用 root 运行这个卸载脚本；它移除的是当前桌面用户的程序。" >&2
    exit 1
fi

rm -f "$BIN_DIR/neko-osk"
rm -f "$DATA_DIR/applications/neko-osk.desktop"
rm -f "$DATA_DIR/icons/hicolor/scalable/apps/neko-osk.svg"
rm -f "$DATA_DIR/icons/hicolor/128x128/apps/neko-osk.png"
rm -f "$CONFIG_DIR/autostart/neko-osk.desktop"

if command -v update-desktop-database >/dev/null 2>&1; then
    update-desktop-database "$DATA_DIR/applications" >/dev/null 2>&1 || true
fi
if command -v gtk-update-icon-cache >/dev/null 2>&1; then
    gtk-update-icon-cache -q -t "$DATA_DIR/icons/hicolor" >/dev/null 2>&1 || true
fi
if command -v kbuildsycoca6 >/dev/null 2>&1; then
    kbuildsycoca6 --noincremental >/dev/null 2>&1 || true
fi

cat <<'EOF'
已移除 Neko OSK 的可执行文件、启动器、图标和登录自启动项。
主题偏好仍保留在 ~/.config/Neko/Neko OSK.conf；源码和构建目录未删除。
EOF
