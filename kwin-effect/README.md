# Neko Liquid Glass（KWin 效果插件）

这是 Neko OSK 的可选物理折射组件。它在 KWin 里为 Neko OSK 的键盘窗口复制桌面背景，并用折射着色器在窗口背后重绘一块液态玻璃：

- 边缘按圆角矩形/lens 曲线折射、放大背景；
- 可配置色散、轻微磨砂、饱和度、染色和镜面高光；
- 使用 KWin 的 `BackgroundEffectItem` 在背景变化时自动重绘；
- 周期性采样应用提供的文字区域背景亮度，把亮/暗文字模式回传给应用；
- 除整块窗口玻璃外，应用会把当前键盘布局的每个键帽矩形写入运行期文件，效果为每个键帽单独绘制同一套玻璃材质；
- 默认只匹配窗口类 `neko-osk`，不会影响其他窗口。

应用本身通过 KWin D-Bus 的 `org.kde.kwin.Effects.isEffectLoaded("neko-liquidglass")` 检测效果。检测到后，应用自动降低自身 QML 玻璃填充，让 KWin 折射层可见；效果卸载或未安装时自动回退到普通通透玻璃。

键帽几何和文字对比度采样区域通过 `$XDG_RUNTIME_DIR/neko-osk-keys.json` 从应用传给 KWin 效果。效果每 0.5 秒检查该文件，并按文件中的窗口尺寸与当前窗口匹配；因此应用和 KWin 应处于同一个用户 Wayland 会话。

## 自适应文字对比度

应用会把每个键帽、标题、状态文字和顶部按钮的文字采样区域写入几何文件。效果约每 0.35 秒读取一次窗口背后的图像，在每个采样区域内取 5×5 个像素估算平均亮度，并把 0/1 模式写入 `$XDG_RUNTIME_DIR/neko-osk-contrast.json`：

- `1`：亮色文字 + 深色描边（用于暗背景）；
- `0`：深色文字 + 亮色描边（用于亮背景）。

模式切换带有迟滞（约 0.58/0.42 阈值），避免明暗交界处反复，但背景大幅变化后仍会跟随更新。文件带有与应用一致的 `generation`，应用只接受当前布局的结果。`GLTexture::toImage()` 按当前 KWin 6.8 的读取方向处理，需要做垂直翻转。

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
4. 如果当前 KWin 尚未加载该效果，则通过 D-Bus 立即加载。

如果 KWin 当前已经加载过旧版效果，安装脚本会卸载旧效果并提示你注销并重新登录。KWin 不能可靠地在运行中热替换一个已经加载的效果插件代码；注销并重新登录（或重启 KWin）后，新版本才会由 `kwinrc` 重新加载。重新登录后无需再次运行安装脚本。Neko OSK 会在约 2 秒内检测到效果；如果应用已经运行，重启应用即可。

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
| `KeyGlassEnabled` | `true` | 是否为每个键帽单独绘制玻璃 |
| `KeyBezelWidth` | `16` | 键帽边缘折射宽度（比整窗更小，适合小尺寸键帽） |
| `KeyRefraction` | `5` | 键帽边缘最大折射位移 |

修改后可重新加载效果：

```bash
qdbus6 org.kde.KWin /Effects org.kde.kwin.Effects.reconfigureEffect neko-liquidglass
```

## 限制

- 只在 KWin 使用 OpenGL 合成时可用；`supported()` 会在非 OpenGL 合成环境下拒绝加载；
- KWin 效果 API 不稳定，升级 KWin 后必须重新构建本插件；
- 更新插件代码后必须注销并重新登录 KDE 会话（或重启 KWin），KWin 不会可靠地热替换已加载的效果插件；
- 效果只匹配窗口类包含 `neko-osk` 的窗口；若 KWin 侧窗口类改变，请调整 `MatchClass`；
- 物理折射与可选的 KWin 磨砂模糊（`NEKO_OSK_ENABLE_BLUR=1`）是两套效果；如需清晰折射，建议不要同时开启；
- 键帽玻璃依赖应用写入的运行期几何文件；如果应用与 KWin 使用了不同的 `XDG_RUNTIME_DIR`，键帽会只显示整窗玻璃而不会单独折射；
- 文字对比度采样使用 GPU 回读并在约 0.35 秒节流；仍需重建并匹配 KWin 版本；
- 该效果是独立组件，应用在没有它时仍可使用默认通透玻璃。

## 许可证与来源

本目录的内容基于 [liquid-de/liquid-glass-kwin-effect-dock-demo](https://github.com/liquid-de/liquid-glass-kwin-effect-dock-demo) 适配，按 **GPL-3.0-or-later** 发布；完整许可文本见 [LICENSE](LICENSE)。应用本体仍按 MIT 许可发布。
