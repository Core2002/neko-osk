#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
set -euo pipefail

if ! command -v qmake6 >/dev/null 2>&1; then
    echo "需要 qmake6 来查询 Qt 插件目录。" >&2
    exit 1
fi
qt_plugins="$(qmake6 -query QT_INSTALL_PLUGINS)"
target="$qt_plugins/kwin/effects/plugins/neko-liquidglass.so"

if command -v qdbus6 >/dev/null 2>&1; then
    qdbus6 org.kde.KWin /Effects org.kde.kwin.Effects.unloadEffect neko-liquidglass >/dev/null 2>&1 || true
fi
if command -v kwriteconfig6 >/dev/null 2>&1; then
    kwriteconfig6 --file kwinrc --group Plugins --key neko-liquidglassEnabled false
fi

sudo rm -f "$target"
echo "KWin 物理折射效果已卸载。"
