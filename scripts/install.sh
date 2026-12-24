#!/usr/bin/env bash
# Install Neko OSK for the current desktop user (no sudo required).
set -euo pipefail

ROOT="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
WITH_AUTOSTART=0
NO_BUILD=0

usage() {
    cat <<'EOF'
用法：./scripts/install.sh [--autostart] [--no-build]

  --autostart   同时写入登录自启动项（等效于在键盘里点“固定”）
  --no-build    使用已经构建好的 ./neko-osk，不重新运行 qmake/make
  -h, --help    显示帮助

安装位置（用户级，不需要 sudo）：
  可执行文件   ~/.local/bin/neko-osk
  启动器       ~/.local/share/applications/neko-osk.desktop
  图标         ~/.local/share/icons/hicolor/...
EOF
}

for arg in "$@"; do
    case "$arg" in
        --autostart) WITH_AUTOSTART=1 ;;
        --no-build) NO_BUILD=1 ;;
        -h|--help) usage; exit 0 ;;
        *) echo "未知参数：$arg" >&2; usage >&2; exit 2 ;;
    esac
done

if [ "$(id -u)" -eq 0 ]; then
    echo "请不要用 root 运行这个安装脚本；它安装的是当前桌面用户的程序。" >&2
    exit 1
fi

BIN_DIR="${XDG_BIN_HOME:-$HOME/.local/bin}"
DATA_DIR="${XDG_DATA_HOME:-$HOME/.local/share}"
CONFIG_DIR="${XDG_CONFIG_HOME:-$HOME/.config}"

if [ "$NO_BUILD" -eq 0 ]; then
    for tool in qmake6 make g++; do
        if ! command -v "$tool" >/dev/null 2>&1; then
            echo "缺少构建工具：$tool" >&2
            echo "Arch/EndeavourOS 可安装：sudo pacman -S --needed base-devel qt6-base qt6-declarative qt6-wayland layer-shell-qt wayland qt6-svg" >&2
            exit 1
        fi
    done
    if ! command -v wayland-scanner >/dev/null 2>&1; then
        echo "提示：未找到 wayland-scanner；本仓库已包含生成的协议代码，通常不影响构建。" >&2
    fi
    echo "==> 构建 Neko OSK"
    (cd "$ROOT" && qmake6 neko_osk.pro && make -j"$(nproc)")
fi

if [ ! -x "$ROOT/neko-osk" ]; then
    echo "找不到已构建的可执行文件：$ROOT/neko-osk" >&2
    echo "请先运行 qmake6 neko_osk.pro && make，或去掉 --no-build 再安装。" >&2
    exit 1
fi

echo "==> 安装可执行文件、图标和启动器"
install -d "$BIN_DIR"
rm -f "$BIN_DIR/neko-osk"
install -m 0755 "$ROOT/neko-osk" "$BIN_DIR/neko-osk"

install -Dm644 "$ROOT/assets/neko-osk.svg" \
    "$DATA_DIR/icons/hicolor/scalable/apps/neko-osk.svg"
install -Dm644 "$ROOT/assets/neko-osk-128.png" \
    "$DATA_DIR/icons/hicolor/128x128/apps/neko-osk.png"

EXEC_PATH="$BIN_DIR/neko-osk"
EXEC_ESCAPED="${EXEC_PATH//%/%%}"
EXEC_ESCAPED="${EXEC_ESCAPED//\"/\\\"}"
EXEC_QUOTED="\"$EXEC_ESCAPED\""

install -d "$DATA_DIR/applications"
cat > "$DATA_DIR/applications/neko-osk.desktop" <<EOF
[Desktop Entry]
Type=Application
Name=Neko OSK
Name[zh_CN]=Neko 软键盘
GenericName=On-Screen Keyboard
GenericName[zh_CN]=屏幕软键盘
Comment=Apple Liquid Glass style on-screen keyboard
Comment[zh_CN]=苹果液态玻璃风格的 Wayland 软键盘
Exec=$EXEC_QUOTED
Icon=neko-osk
Terminal=false
Categories=Utility;Qt;
Keywords=keyboard;osk;on-screen;屏幕键盘;软键盘;
StartupNotify=false
X-KDE-StartupNotify=false
EOF
chmod 0644 "$DATA_DIR/applications/neko-osk.desktop"

if [ "$WITH_AUTOSTART" -eq 1 ]; then
    echo "==> 写入登录自启动项"
    install -d "$CONFIG_DIR/autostart"
    cat > "$CONFIG_DIR/autostart/neko-osk.desktop" <<EOF
[Desktop Entry]
Type=Application
Name=Neko OSK
Comment=Neko OSK - Apple Liquid Glass style on-screen keyboard
Exec=$EXEC_QUOTED
Icon=neko-osk
Terminal=false
StartupNotify=false
OnlyShowIn=KDE;
X-KDE-autostart-after=panel;
X-GNOME-Autostart-enabled=true
EOF
    chmod 0644 "$CONFIG_DIR/autostart/neko-osk.desktop"
fi

# Refresh optional desktop caches.  Missing helpers are not an error.
if command -v update-desktop-database >/dev/null 2>&1; then
    update-desktop-database "$DATA_DIR/applications" >/dev/null 2>&1 || true
fi
if command -v gtk-update-icon-cache >/dev/null 2>&1; then
    gtk-update-icon-cache -q -t "$DATA_DIR/icons/hicolor" >/dev/null 2>&1 || true
fi
if command -v kbuildsycoca6 >/dev/null 2>&1; then
    kbuildsycoca6 --noincremental >/dev/null 2>&1 || true
fi

cat <<EOF

安装完成。

  启动：  $BIN_DIR/neko-osk &
          或者从应用程序菜单打开 “Neko OSK / Neko 软键盘”。

键盘会通过 LayerShell 自动停靠在底部任务栏上方。
在键盘里点“固定”可以打开/关闭登录自启动；也可以使用：
  ./scripts/install.sh --autostart

想把启动器固定到任务栏：在应用程序菜单里右键 “Neko OSK” →
“固定到任务栏”（Pin to Taskbar），然后点击它即可显示已经在运行的键盘。
系统托盘里也会有一个 Neko 软键盘图标，左键切换显示/隐藏。
EOF
