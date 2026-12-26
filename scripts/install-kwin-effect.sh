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

loaded_before=false
if command -v qdbus6 >/dev/null 2>&1; then
    if [[ "$(qdbus6 org.kde.KWin /Effects \
        org.kde.kwin.Effects.isEffectLoaded neko-liquidglass 2>/dev/null || true)" == "true" ]]; then
        loaded_before=true
    fi
fi

sudo install -Dm755 "$plugin" "$target"

if command -v kwriteconfig6 >/dev/null 2>&1; then
    kwriteconfig6 --file kwinrc --group Plugins --key neko-liquidglassEnabled true
    kwriteconfig6 --file kwinrc --group Effect-neko-liquidglass --key MatchClass neko-osk
    kwriteconfig6 --file kwinrc --group Effect-neko-liquidglass --key DodgeWindows false
fi

if command -v qdbus6 >/dev/null 2>&1; then
    qdbus6 org.kde.KWin /Effects org.kde.kwin.Effects.unloadEffect neko-liquidglass >/dev/null 2>&1 || true
fi

if [[ "$loaded_before" == "true" ]]; then
    cat <<'EOF'
KWin 当前会话已经加载过旧版 neko-liquidglass。KWin 不会可靠地热替换已加载的效果插件代码。
旧效果已从当前 KWin 卸载；请注销当前 KDE 会话并重新登录（或重启 KWin），新版本会由 kwinrc 自动加载。
重启 KWin 后无需再次运行本脚本。重启之前，按键折射和文字自适应不会生效。
EOF
elif command -v qdbus6 >/dev/null 2>&1; then
    if qdbus6 org.kde.KWin /Effects org.kde.kwin.Effects.loadEffect neko-liquidglass >/dev/null 2>&1; then
        echo "KWin 物理折射效果已安装并加载。"
    else
        echo "效果已安装；如果当前会话未加载，请注销并重新登录（或重启 KWin）后生效。"
    fi
else
    echo "效果已安装；请注销并重新登录 KWin 会话后生效。"
fi

echo "重启 KWin 后重新启动 Neko OSK；应用约 2 秒内会检测到效果并切换渲染。"
