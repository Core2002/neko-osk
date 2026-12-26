#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
set -euo pipefail

here="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
effect_dir="$here/kwin-effect"
build_dir="$effect_dir/build"

if ! command -v cmake >/dev/null 2>&1; then
    echo "需要 cmake 来构建 KWin 效果插件；例如在 Arch 上运行：sudo pacman -S cmake" >&2
    exit 1
fi
if ! command -v qmake6 >/dev/null 2>&1; then
    echo "需要 qmake6 来查询 Qt 插件目录。" >&2
    exit 1
fi

cmake -S "$effect_dir" -B "$build_dir" -DCMAKE_BUILD_TYPE=Release
cmake --build "$build_dir" --parallel "$(nproc)"
plugin="$build_dir/plugins/kwin/effects/plugins/neko-liquidglass.so"
if [[ ! -f "$plugin" ]]; then
    echo "构建产物不存在：$plugin" >&2
    exit 1
fi

qt_plugins="$(qmake6 -query QT_INSTALL_PLUGINS)"
target="$qt_plugins/kwin/effects/plugins/neko-liquidglass.so"
if [[ -z "$qt_plugins" ]]; then
    echo "无法定位 Qt 插件目录。" >&2
    exit 1
fi

sudo install -Dm755 "$plugin" "$target"

if command -v kwriteconfig6 >/dev/null 2>&1; then
    kwriteconfig6 --file kwinrc --group Plugins --key neko-liquidglassEnabled true
    kwriteconfig6 --file kwinrc --group Effect-neko-liquidglass --key MatchClass neko-osk
    kwriteconfig6 --file kwinrc --group Effect-neko-liquidglass --key DodgeWindows false
fi

if command -v qdbus6 >/dev/null 2>&1; then
    qdbus6 org.kde.KWin /Effects org.kde.kwin.Effects.unloadEffect neko-liquidglass >/dev/null 2>&1 || true
    if qdbus6 org.kde.KWin /Effects org.kde.kwin.Effects.loadEffect neko-liquidglass >/dev/null 2>&1; then
        echo "KWin 物理折射效果已安装并加载。"
    else
        echo "效果已安装；如果当前会话未加载，请注销并重新登录（或重启 KWin）后生效。"
    fi
else
    echo "效果已安装；请重新登录 KWin 会话后生效。"
fi

echo "Neko OSK 会在约 2 秒内检测到物理折射效果并切换渲染；如果应用仍在运行且未切换，请重启应用。"
