# Neko Liquid Glass（KWin 效果插件）

这是 Neko OSK 的可选物理折射组件。它在 KWin 里为 Neko OSK 的键盘窗口复制桌面背景，并用折射着色器在窗口背后重绘一块液态玻璃：

- 边缘按圆角矩形/lens 曲线折射、放大背景；
- 可配置色散、轻微磨砂、饱和度、染色和镜面高光；
- 使用 KWin 的 `BackgroundEffectItem` 在背景变化时自动重绘；
- 默认只匹配窗口类 `neko-osk`，不会影响其他窗口。

应用本身通过 KWin D-Bus 的 `org.kde.kwin.Effects.isEffectLoaded("neko-liquidglass")` 检测效果。检测到后，应用自动降低自身 QML 玻璃填充，让 KWin 折射层可见；效果卸载或未安装时自动回退到普通通透玻璃。

## 构建与安装

需要 KWin 头文件、Qt 6、KF6 Config/CoreAddons 和 CMake。Arch/EndeavourOS：

```bash
sudo pacman -S --needed base-devel cmake kwin qt6-base qt6-declarative kconfig kcoreaddons
./scripts/install-kwin-effect.sh
```

安装脚本会：

1. 构建 `kwin/effects/plugins/neko-liquidglass.so`；
2. 安装到 `$(qmake6 -query QT_INSTALL_PLUGINS)/kwin/effects/plugins/`（需要 sudo）；
3. 在 `kwinrc` 中启用效果并设置 `MatchClass=neko-osk`；
4. 尝试通过 KWin D-Bus 立即加载效果。

如果效果没有立即加载，请注销并重新登录 KDE 会话。Neko OSK 会在约 2 秒内检测到效果；如果应用已经运行，也可以重启应用。

卸载：

```bash
./scripts/uninstall-kwin-effect.sh
```

或者手动卸载：移除上述 `.so`，并在 `kwinrc` 中取消启用 `neko-liquidglass`。

## 配置

配置位于 `~/.config/kwinrc` 的 `[Effect-neko-liquidglass]` 组。默认值在插件源码中：

| 键 | 默认值 | 说明 |
|---|---|---|
| `MatchClass` | `neko-osk` | 按窗口类匹配（不区分大小写） |
| `MatchCaption` | `Neko OSK` | 按窗口标题精确匹配；Neko OSK 的 layer-shell 窗口标题为空，通常由 `MatchClass` 匹配 |
| `CornerRadius` | `30` | 玻璃圆角半径，需与键盘面板一致 |
| `Squircle` | `2` | 圆角超椭圆指数 |
| `BezelWidth` | `160` | 折射边缘宽度（越大，更多区域参与折射） |
| `Refraction` | `32` | 边缘最大折射位移 |
| `Aberration` | `0.12` | 色散强度 |
| `BlurRadius` | `0.3` | 轻微磨砂半径 |
| `Saturation` | `1.08` | 背景饱和度 |
| `Tint` | `255,255,255,10` | 玻璃染色 RGBA |
| `Highlight` | `0.35` | 镜面边缘高光强度 |
| `ShapeInsetTop` / `ShapeInsetBottom` | `0` | 顶部/底部不绘制玻璃的区域 |

修改后可重新加载效果：

```bash
qdbus6 org.kde.KWin /Effects org.kde.kwin.Effects.reconfigureEffect neko-liquidglass
```

## 限制

- 只在 KWin 使用 OpenGL 合成时可用；`supported()` 会在非 OpenGL 合成环境下拒绝加载；
- KWin 效果 API 不稳定，升级 KWin 后必须重新构建本插件；
- 效果只匹配窗口类包含 `neko-osk` 的窗口；若 KWin 侧窗口类改变，请调整 `MatchClass`；
- 物理折射与可选的 KWin 磨砂模糊（`NEKO_OSK_ENABLE_BLUR=1`）是两套效果；如需清晰折射，建议不要同时开启；
- 该效果是独立组件，应用在没有它时仍可使用默认通透玻璃。

## 许可证与来源

本目录的内容基于 [liquid-de/liquid-glass-kwin-effect-dock-demo](https://github.com/liquid-de/liquid-glass-kwin-effect-dock-demo) 适配，按 **GPL-3.0-or-later** 发布；完整许可文本见 [LICENSE](LICENSE)。应用本体仍按 MIT 许可发布。
