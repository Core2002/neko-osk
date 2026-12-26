# Neko 软键盘（Neko OSK）

[![Build](https://github.com/Core2002/neko-osk/actions/workflows/build.yml/badge.svg)](https://github.com/Core2002/neko-osk/actions/workflows/build.yml)

一个面向 **KDE Plasma 6 / Wayland / KWin** 的苹果 Liquid Glass 风格屏幕软键盘。
它通过 LayerShell 默认停靠在底部任务栏上方，可按住顶部栏拖到其他位置，支持 1/2 尺寸和完整 105 键布局，默认使用能看见背景文字的通透玻璃，并可选用 KWin 合成器效果实现物理折射，不抢目标窗口的输入焦点，
并把按键作为普通 evdev 键事件送入系统，因此可以与现有的 fcitx5 中文输入法同时工作。

<p>
  <img src="docs/preview-light.png" alt="浅色紧凑键盘" width="49%">
  <img src="docs/preview-dark.png" alt="深色紧凑键盘" width="49%">
</p>
<p>
  <img src="docs/preview-full.png" alt="完整 105 键键盘" width="49%">
  <img src="docs/preview-half.png" alt="1/2 尺寸紧凑键盘" width="49%">
</p>
<p>
  <img src="docs/preview-transparency.png" alt="背景文字透过通透玻璃" width="100%">
</p>

> 预览图：KDE Plasma 6.8.4 / KWin 6.8.4、1366×768、KDE “Next” 壁纸；截图均不含系统任务栏。上排为浅色/深色紧凑键盘，下排为完整键盘与 1/2 尺寸紧凑键盘。最后一张是通透模式示意：默认不启用 KWin 模糊，背景文字可透过玻璃看到（测试背景）。

## 功能

- **通透液态玻璃风格**：未启用物理折射效果时，默认不使用会遮挡文字的 KWin 背景模糊，以低不透明度渐变、顶部镜面高光、边缘高光、色散光晕和键帽描边呈现玻璃质感；可通过 `NEKO_OSK_ENABLE_BLUR=1` 开启 KWin 磨砂背景模糊。
- **物理折射液态玻璃（可选）**：安装 `kwin-effect/` 的 KWin 效果插件后，键盘背后的桌面会经边缘透镜、色散和镜面高光重绘；整块面板和每个键帽都会分别绘制自己的折射玻璃。应用检测到效果加载后会自动降低自身 QML 玻璃填充，让背景折射可见。未安装时回退默认通透玻璃。
- **自适应文字对比度**：物理折射效果会采样每个键帽、标题、状态文字和顶部按钮背后的实际背景亮度，应用据此动态切换文字填充色和描边色：亮背景用暗字+亮描边，暗背景用亮字+暗描边；背景一半黑一半白或动态变化时，不同区域会分别选色。
- **鼠标操作**：紧凑布局 64 键、完整布局 105 键；全部按键完整显示、不裁切；支持悬停、按下动效与按键提示。
- **固定在任务栏上方**：LayerShell 顶层面板，启动时自动避开底部 Plasma 任务栏；在停靠状态下读取面板厚度并每 2 秒轮询一次，面板高度变化后会自动重新停靠。
- **可拖动**：按住顶部栏（按钮以外区域）即可移动键盘，窗口位置会记住并在下次启动时恢复；双击顶部栏或使用托盘菜单可重新停靠到任务栏上方。拖动被限制在屏幕内，且不会覆盖底部任务栏。
- **紧凑顶部栏**：顶部栏高度从 34 px 收窄到 26 px，并带有点状拖动柄；键盘整体高度也随之缩短。
- **1/2 尺寸**：顶部栏 `½` 按钮把键盘缩到默认宽度的一半；按键、间隙和字号按新尺寸重新计算，顶部栏按钮保持可读可点击；按钮变为 `1×` 时点击还原默认大小。
- **完整键盘**：顶部栏 `全键` 按钮在 64 键紧凑布局与 105 键完整布局之间切换；完整布局包含 F1–F12、PrtSc/ScrollLock/Pause、导航区、Win/Menu、数字小键盘，并保留 `中/英` 键。
- **模式记忆**：`1/2` 与 `全键` 状态会和主题、玻璃透明度一起保存在 `~/.config/Neko/Neko OSK.conf`，下次启动恢复。
- **物理键盘状态同步**：Caps、Shift、NumLock、ScrollLock 的激活状态跟随物理键盘；点击软 Caps / Num / ScrLk 键会发送真实锁定键，系统锁定状态和指示灯双向同步。
- **不抢焦点**：LayerShell 的 `KeyboardInteractivityNone` + `Qt::WindowDoesNotAcceptFocus`；点击键盘不会让目标输入框失焦。
- **与 fcitx5 协同**：按键通过 KWin 的 fake-input 协议进入 KWin 正常输入管线，fcitx5 会像收到实体键盘那样收到事件，拼音预编辑与候选窗正常显示。
- **不修改 fcitx5**：不注册成输入法，不写 fcitx5 配置，不调用它的虚拟键盘接口，也不会在 fcitx5 未运行时自行启动它。
- **完整 5 行紧凑布局**：数字行、QWERTY 字母、标点、Tab、Caps、Shift、Ctrl、Alt、Win、Enter、Backspace、方向键、空格、中/英切换键。
- **中/英切换**：通过 fcitx5 标准 D-Bus 接口 `Toggle` 切换；顶部栏状态胶囊实时显示 `fcitx5 · 中文 / 英文 / 待命`。
- **固定与退出只在托盘**：登录自启动（写入 / 删除 `~/.config/autostart/neko-osk.desktop`）和退出程序不在顶部栏提供入口，统一放在托盘右键菜单，避免误触；顶部栏只保留主题、`½`、`全键` 和隐藏按钮。
- **系统托盘与单实例**：托盘图标左键显示/隐藏，右键菜单提供显示/隐藏、固定、重新停靠、玻璃透明度、退出；再次运行程序会唤醒已有实例。
- **浅色 / 深色切换**：`◐` 按钮切换玻璃主题；选择会保存到 `~/.config/Neko/Neko OSK.conf`。
- **玻璃透明度可调**：托盘右键 → “玻璃透明度”，提供“极透明 / 更透明 / 默认 / 更不透明 / 最不透明”五档；只调整玻璃填充，文字、描边、边缘高光和交互高亮保持不变；选择会保存到配置文件。
- **低占用**：界面使用 Qt Quick 软件场景图渲染，在测试机上本进程空闲 CPU 约 1%（其中包含 20 Hz 的物理键盘状态轮询），常驻内存约 150 MB。

## 系统要求

已在以下环境完整测试：

- EndeavourOS x86_64
- KDE Plasma 6.8.4 / KWin 6.8.4 / Wayland（单屏 1366×768）
- Qt 6.12.1
- fcitx5 5.1.25 + fcitx5-chinese-addons（pinyin）

运行要求：

- **KDE Plasma Wayland 会话**，使用 KWin 合成器（X11 不支持本程序）；
- KWin 提供 `org_kde_kwin_fake_input`（发送按键必需）；
- KWin 提供 `ext_background_effect_manager_v1`（可选；设置 `NEKO_OSK_ENABLE_BLUR=1` 时启用磨砂背景模糊）；
- KWin 提供 `zwp_relative_pointer_manager_v1`（拖动窗口；KWin 默认提供）；
- XWayland / X11 `DISPLAY` 与 XKB（读取物理 Shift 状态；KDE Wayland 默认提供）；
- 可读的 `/sys/class/leds`（同步 Caps / Num / Scroll Lock LED；缺失时 Caps / Num 尝试回退 XKB）；
- （可选）物理折射效果插件，需要 KWin OpenGL 合成；详见下文“物理折射液态玻璃”；
- 安装 LayerShellQt。

构建依赖（Arch / EndeavourOS）：

```bash
sudo pacman -S --needed base-devel qt6-base qt6-declarative qt6-wayland \
    layer-shell-qt wayland libx11 qt6-svg
```

fcitx5 是运行时可选依赖：没有运行时软键盘仍可输入英文，顶部栏会显示“fcitx5 · 待命”，“中/英”键不会生效。

构建可选的 KWin 物理折射效果还需要（Arch / EndeavourOS）：

```bash
sudo pacman -S --needed base-devel cmake kwin qt6-base qt6-declarative \
    kconfig kcoreaddons
```

## 构建与运行

```bash
qmake6 neko_osk.pro
make -j"$(nproc)"
./neko-osk
```

程序已把 QML、图标和 Wayland 协议代码编进可执行文件，运行时不依赖源码目录。
首次启动会显示在底部任务栏上方，并注册系统托盘图标。

也可使用安装脚本安装到当前用户目录（不需要 sudo）：

```bash
./scripts/install.sh              # 安装到 ~/.local/bin 和应用程序菜单，不写自启动
./scripts/install.sh --autostart  # 同时写入 ~/.config/autostart/neko-osk.desktop
```

卸载：

```bash
./scripts/uninstall.sh
```

### 物理折射液态玻璃（KWin 效果插件）

KWin 提供给普通客户端的 `ext_background_effect_v1` 只能开关背景模糊，不能自定义折射；真正的物理折射由 `kwin-effect/` 里的 KWin 合成器效果完成。安装一次：

```bash
./scripts/install-kwin-effect.sh
```

脚本会构建 `neko-liquidglass.so`，以 sudo 安装到 Qt 的 KWin 效果插件目录，并在 `kwinrc` 中启用效果。首次安装时会在当前 KWin 中立即加载；如果 KWin 当前已经加载过旧版效果，脚本不会假装热更新成功：它会卸载旧效果，并提示你注销并重新登录。KWin 不能在运行中可靠地热替换已加载的效果插件代码，只重启 Neko OSK 不够。

安装后，KWin 会在 Neko OSK 窗口背后复制桌面背景并用折射着色器重绘；Neko OSK 通过 KWin D-Bus 检测到 `neko-liquidglass` 已加载后，会自动把 QML 层玻璃填充降到当前“玻璃透明度”档位的 28%，以显示 KWin 折射层；效果未安装或被禁用时，应用自动回到普通通透玻璃。

开启物理折射时，应用还会把当前布局中每个键帽的矩形写入运行期目录（`$XDG_RUNTIME_DIR/neko-osk-keys.json`）。KWin 效果按这些矩形为每个键帽分别绘制同一套玻璃材质；键帽边缘的默认折射范围比整窗小（`KeyBezelWidth=16`、`KeyRefraction=5`，整窗为 `160` / `32`），可在 `kwinrc` 中调整。

KWin 效果还会周期性采样键帽、标题、状态文字和顶部按钮背后的背景亮度，并把结果回传应用；应用据此为每个区域动态选择文字填充色和描边色。亮背景选用深色文字+亮色描边，暗背景选用亮色文字+深色描边；采样约每 0.35 秒更新一次，并带有迟滞以避免在明暗交界处来回闪烁。未加载 KWin 效果时，应用仍使用主题配色和高对比度描边作为回退。

GitHub Release 的主程序产物不包含需要系统级安装的 KWin 效果；效果需要按本节从源码构建安装。

<p>
  <img src="docs/preview-refraction.png" alt="KWin 物理折射效果（测试背景）" width="100%">
</p>

> 物理折射效果示意：KWin 合成器实时复制并折射键盘背后的桌面文字；面板与每个键帽各自拥有一块折射玻璃（嵌套 KWin 测试环境；截图不含系统任务栏）。

<p>
  <img src="docs/preview-adaptive.png" alt="半黑半白背景下的自适应文字对比度" width="100%">
</p>

> 自适应文字对比度示意：背景左侧为黑色、右侧为白色，左侧使用亮色文字/暗色描边，右侧使用暗色文字/亮色描边（嵌套 KWin 测试环境；截图不含系统任务栏）。

该效果只匹配窗口类 `neko-osk`，需要 KWin 的 OpenGL 合成。KWin 效果 API 不稳定，升级 KWin 后需要重新运行安装脚本重建插件。卸载：

```bash
./scripts/uninstall-kwin-effect.sh
```

详细配置项（`[Effect-neko-liquidglass]`）和限制见 [kwin-effect/README.md](kwin-effect/README.md)。

## GitHub Actions 自动构建

推送到 `main`、提交 Pull Request、推送 `v*` 标签或在 Actions 页面手动运行工作流时，[build.yml](.github/workflows/build.yml) 会在 Arch Linux 容器内执行 `qmake6` 和 `make`。推送 `v*` 标签时还会自动创建 GitHub Release；标签必须等于 `v<项目版本>`（当前项目版本为 `1.3.0`，因此标签为 `v1.3.0`），否则 Release 步骤会失败。

- Actions Artifact `neko-osk-<版本>-linux-x86_64`：二进制、`README.md`、`LICENSE`、`build-info.txt`、同名 `.tar.gz` 和 `.sha256`；
- GitHub Release 附件：原始二进制 `neko-osk`、`.tar.gz` 和 `.sha256`，Release Notes 由 GitHub 自动生成；
- 构建日志中会在容器内执行 `QT_QPA_PLATFORM=offscreen ./neko-osk --version` 做启动冒烟测试。

在仓库 **Actions → Build → 对应运行记录 → Artifacts** 下载，Artifact 保留 30 天；Release 附件长期保留。最新发布见 [Releases](https://github.com/Core2002/neko-osk/releases/latest)。产物动态链接 Arch Linux 当前的 Qt 6 / LayerShellQt，面向 EndeavourOS / Arch Linux 使用。

## 停靠、拖动与固定

这个程序不是 Plasma 面板小部件，而是通过 LayerShell 停靠在任务栏上方的窗口：

- 键盘窗口启动时位于底部任务栏上方，并自动读取 Plasma 面板厚度避免遮挡任务栏；
- 按住顶部栏（拖动柄、标题、状态或空白处，不含按钮）可以拖动窗口。窗口位置会保存，下一次启动仍在原处；
- 双击顶部栏，或使用托盘菜单“重新停靠到任务栏上方”，可以恢复默认停靠位置；
- “固定”（登录自启动）和“退出”已从顶部栏移除，统一放在托盘右键菜单；顶部栏只保留主题、`½`、`全键` 和隐藏按钮；
- 系统托盘图标位于任务栏中，左键切换显示/隐藏；
- 如果希望从任务栏一键呼出，可在应用程序菜单里右键 **Neko OSK**，选择“**固定到任务栏**”（Pin to Taskbar）。再次点击该启动器会显示已经运行的实例。

> 说明：因为窗口是 LayerShell 面板，不会出现在普通任务栏的窗口列表里；请用托盘图标或应用启动器来显示/隐藏它。

## 使用方法

| 操作 | 说明 |
|---|---|
| 数字、字母、标点 | 单击输入。数字行左上角显示 Shift 符号（如 `1` 上的 `!`）。 |
| `Shift` / `Ctrl` / `Alt` / `Win` | 单击粘滞到下个普通按键；再点一次取消。支持 `Ctrl+A`、`Shift+字母`、`Win+...` 等组合。紧凑键盘和完整键盘都提供 Win 键；完整键盘的左右 Win 都产生 Meta。 |
| `Caps` | 直接切换系统 Caps Lock；字母大小写和 Caps 键激活状态与物理键盘同步。 |
| `Num` / `ScrLk` | 仅完整键盘提供；直接切换系统 NumLock / Scroll Lock，激活状态跟随物理键盘 LED。 |
| `Backspace` | 单击退格；按住约 0.4 秒后连续删除。 |
| `中/英` | 通过 D-Bus 切换 fcitx5 的中文/英文状态；开启时按键变蓝。 |
| 方向键 / Esc / Enter / Tab | 正常发送对应键码；Esc 仅完整键盘提供。 |
| `◐` | 切换浅色 / 深色玻璃主题并记住选择。 |
| `½` / `1×` | 在 1/2 尺寸和默认大小之间切换；缩小后顶部栏按钮仍保持可点击尺寸。 |
| `全键` | 在 64 键紧凑键盘和 105 键完整键盘之间切换。 |
| `–` | 隐藏到系统托盘。 |
| 托盘右键 → 玻璃透明度 | 在“极透明 / 更透明 / 默认 / 更不透明 / 最不透明”之间切换；只改变玻璃填充的透明度，不影响文字可读性和玻璃边缘高光。 |
| 按住顶部栏（按钮以外） | 拖动键盘到任意位置；位置会被记住，且限制在屏幕内、任务栏上方。 |
| 双击顶部栏 | 重新停靠到任务栏上方。 |

> `½` 只缩小键盘，顶部栏按钮仍保留默认大小以便点击；`全键` 与 `½` 可以同时开启，此时完整键盘会非常紧凑，键帽文字也会很小，建议完整键盘使用默认大小。

> “固定”（登录自启动）、“重新停靠”和“退出”只在托盘右键菜单里；顶部栏没有“固定”和“退出”按钮，避免误触。物理 Shift 按下时软 Shift 会同步高亮并按物理状态切换字母大小写；软 Shift 本身仍是单次粘滞语义。

**输入流程**：先点击目标程序的输入框，再点击软键盘按键。键盘不会获取焦点，因此可以连续点击并保持 fcitx5 候选窗可见。

## 为什么不和 fcitx5 冲突

这是本程序的核心设计：

1. **不注册为输入法**：程序不实现 `zwp_text_input_v3` / `zwp_input_method_v2`，不设置 `QT_IM_MODULE`，不往 fcitx5 的配置里写任何内容。
2. **发送真实键盘事件**：通过 KWin 的 `org_kde_kwin_fake_input` 协议发送 `KEY_Q`、`KEY_LEFTCTRL` 等 evdev 键码。KWin 将它们送进与实体键盘相同的输入管线，所以 fcitx5 会正常收到按键并弹出候选窗。
3. **不抢焦点**：键盘窗口不接收键盘焦点，鼠标点击只发给键盘界面，目标输入框仍然是活动输入上下文；fcitx5 的预编辑和候选窗不会丢失。
4. **IME 切换只用标准接口**：`ImeBridge` 只轮询 `org.fcitx.Fcitx.Controller1.State`，点击“中/英”时调用 `Toggle`；如果 fcitx5 没有运行，则不调用，也不会尝试启动它。

测试中已验证：点击软键盘输入 `qwer`，切换中文后输入拼音，候选窗出现并可用空格提交“你好”；目标输入框始终保持焦点。

## 性能处理

界面本身是静态玻璃材质，悬停、按下、主题切换等微动效按需触发重绘。
最初版本在旧 CPU（i3-2350M、llvmpipe）上播放持续的液态光晕动画时，本进程 CPU 占用可达 240% 以上；最终版做了两项处理：

- 默认不使用 Qt Quick 的 GPU 场景图，而是使用 **软件场景图**：内存从约 284 MB 降到约 130 MB（当前含完整键盘、尺寸模式和物理键盘状态轮询约 150 MB），线程数从 18 降到 9，空闲 CPU 约 1%；
- 默认关闭持续背景动画，只在交互时重绘。

默认的透玻璃由 QML 的半透明层、描边和高光完成，不使用 KWin 模糊；设置 `NEKO_OSK_ENABLE_BLUR=1` 时，背景模糊才由 KWin 的 Blur 特效完成。

开启物理折射后，背景采样和折射由 KWin 在 GPU 上完成，Neko OSK 自身仍使用软件场景图；QML 玻璃填充会自动降低。文字对比度采样约每 0.35 秒回读一次窗口背景，同样在 KWin 合成器进程中完成。

可选环境变量：

```bash
# 强制本次启动的玻璃主题（不会被切换按钮覆盖保存）
NEKO_OSK_THEME=dark ./neko-osk
NEKO_OSK_THEME=light ./neko-osk

# 可选：启用 KWin 磨砂背景模糊（默认关闭，关闭时背景文字更清楚）
NEKO_OSK_ENABLE_BLUR=1 ./neko-osk

# 调试：强制开启/关闭物理折射渲染模式（默认由 KWin 效果加载状态决定）
NEKO_OSK_PHYSICAL_REFRACTION=1 ./neko-osk
NEKO_OSK_PHYSICAL_REFRACTION=0 ./neko-osk

# 开启背景色团缓慢漂移（默认关闭；软件渲染下会明显增加 CPU 占用）
NEKO_OSK_AMBIENT_MOTION=1 ./neko-osk
```

## 实现结构

```
.github/workflows/build.yml     GitHub Actions：Arch 容器构建并上传产物
neko_osk.pro                    qmake 工程
resources.qrc                   QML / 图标资源
protocols/
  fake-input.xml                KWin fake-input 协议定义（LGPL-2.1-or-later）
  ext-background-effect-v1.xml  背景模糊协议定义（MIT）
  relative-pointer-unstable-v1.xml  拖动所需的相对指针协议（MIT）
src/
  main.cpp                      QApplication、单实例、软件场景图、装载 QML
  appcontroller.{h,cpp}         窗口、LayerShell、拖动与位置、尺寸/布局模式、托盘、固定/自启动、物理键盘状态桥接、主题、玻璃透明度、KWin 折射检测、键帽几何与文字对比度采样
  keyinjector.{h,cpp}           通过 fake-input 发送 evdev 键事件
  imebridge.{h,cpp}             fcitx5 D-Bus 状态查询与切换
  physicalkeyboard.{h,cpp}      物理键盘 Shift/Caps/Num/Scroll 状态读取
  backgroundblur.{h,cpp}        可选的 ext_background_effect 背景模糊
  panelgeometry.{h,cpp}         从 Plasma 配置读取底部任务栏高度
  protocols/                    wayland-scanner 生成的协议绑定
  qml/
  Main.qml                      窗口、背景、紧凑/完整键盘布局、尺寸模式、输入状态、键帽几何
  GlassKey.qml                  单个玻璃键帽（内边距、字号和文字描边随尺寸缩放）
  HeaderButton.qml              顶部栏玻璃按钮
assets/                         图标与色团贴图
kwin-effect/                    可选 KWin 物理折射效果（GPL-3.0-or-later）
  src/                          效果源码、工厂、着色器、资源
  README.md                     构建、安装与效果配置说明
scripts/install.sh              用户级安装脚本
scripts/uninstall.sh            卸载脚本
scripts/install-kwin-effect.sh  构建、安装并加载 KWin 物理折射效果
scripts/uninstall-kwin-effect.sh  卸载 KWin 物理折射效果
docs/                           预览图
```

主要技术点：

- **LayerShellQt**：`LayerTop` + 左上锚点 + 负排他区（`-1`），`KeyboardInteractivityNone`；窗口位置由 `AppController` 通过 layer-shell margins 管理；
- **位置避让**：解析 `plasma-org.kde.plasma.desktop-appletsrc` 与 `plasmashellrc` 中的面板 `location` / `thickness`，底部任务栏高度 + 8 px 间距；
- **拖动**：通过相对指针协议获取不受窗口移动影响的鼠标位移，直接提交 `wl_surface` 应用新的 margins，因此静态界面不需要为每个拖动帧重绘；位置、“停靠/手动”模式以及尺寸/键盘布局状态写入 QSettings；
- **可选真实模糊**：设置 `NEKO_OSK_ENABLE_BLUR=1` 时绑定 `ext_background_effect_manager_v1`，为窗口表面提交 `wl_region` 模糊区域；默认不启用，以便背景文字透过玻璃可见；
- **物理折射**：可选的 `kwin-effect` 在 KWin 合成阶段复制键盘背后背景，用边缘透镜 shader 重绘并叠加色散/镜面高光；应用通过 `org.kde.KWin /Effects` 的 `isEffectLoaded("neko-liquidglass")` 检测效果，并在 QML 中降低玻璃填充；键帽矩形由 QML 布局导出给效果，每块键帽单独绘制折射玻璃；可通过 `NEKO_OSK_PHYSICAL_REFRACTION=0/1` 强制覆盖；
- **自适应文字对比度**：KWin 效果按文字采样区域带回背景亮度，应用通过 `contrastMode` 在亮字/暗字及对应描边之间切换；背景变化时反馈文件更新，QML 颜色随之刷新；
- **物理键盘同步**：每 50 ms 读取 `/sys/class/leds` 中的 Caps/Num/Scroll LED 状态，并通过 XWayland/XKB 读取物理 Shift；软 Caps/Num/ScrLk 发送真实锁定键，Caps/Shift 标签随物理状态更新；
- **按键注入**：独立 Wayland 连接；`authenticate` 后按 `Ctrl/Alt/Meta/Shift` 顺序按下修饰键，按下并释放键码，延迟 20 ms 释放修饰键，避免 Chromium 等应用忽略组合键；
- **两套键盘布局**：紧凑布局为 5 行、每行 15 个单位；完整布局为 6 行、23 个单位，使用带 `x/y/w/h` 的按键模型，数字小键盘的 `+` 和 `Enter` 跨两行；
- **尺寸切换**：1/2 模式重新计算窗口宽度、键宽/键高、间隙和字号，而不是做位图缩放；顶部栏保留默认可点击尺寸；
- **软件场景图**：`QQuickWindow::setSceneGraphBackend("software")`，使旧机器上静态界面保持极低 CPU 占用。

## 已知限制

- 仅支持 **KDE Plasma / Wayland / KWin**；没有 X11 实现。非 KWin 合成器即使提供 LayerShell，也无法注入按键或使用 KWin 的 fake-input。
- 字母与标点按 **US QWERTY** 键码发送，假定系统/输入法使用 `us` 布局（当前环境的 fcitx5 默认布局为 `us`）。
- 默认是 64 键紧凑键盘；完整键盘为 US ANSI 104 键布局加上原有的 `中/英` 键，共 105 键。
- `Shift/Ctrl/Alt/Win` 是单次粘滞语义；完整键盘的左右修饰键共享同一个粘滞状态。
- `½` 模式保持顶部栏按钮为默认可点击大小；同时开启 `½` 与 `全键` 时完整键盘会非常紧凑、键帽文字很小，建议完整键盘使用默认大小。
- 目前主要面向单屏 + 底部任务栏；多屏时会显示在主屏，面板高度只读取全局配置；任务栏不在底部时，键盘仍然贴在屏幕底边。
- 只有 `Backspace` 支持按住连发，其他按键不连发。
- 默认的 QML 玻璃不启用 KWin 模糊；设置 `NEKO_OSK_ENABLE_BLUR=1` 可启用 KWin 磨砂背景模糊。物理折射需要按上文安装 KWin 效果插件；该插件只支持 KWin 的 OpenGL 合成，且 KWin 效果 API 不稳定，升级 KWin 后需要重新构建。
- 物理折射效果按窗口类 `neko-osk` 匹配；如果 KWin 侧窗口类发生变化，应用会自动回退默认玻璃，需要在 `[Effect-neko-liquidglass]` 中调整 `MatchClass`。
- 更新 KWin 物理折射插件后，必须注销并重新登录 KDE Wayland 会话（或重启 KWin）才能让 KWin 加载新插件代码；仅重新加载效果或重启 Neko OSK 不够。
- 动态文字对比度依赖已加载的 KWin 物理折射效果；效果未安装或未加载时，应用只能使用主题配色和高对比度描边，不会按局部背景采样。
- 物理 Shift 状态通过 XWayland/X11 XKB 读取；如果没有 XWayland，Caps/Num/Scroll 仍可通过 LED 同步，但 Shift 仅保留软键盘的粘滞高亮。
- Caps/Num/Scroll 指示灯依赖系统 `/sys/class/leds`；没有对应 LED 时 Caps/Num 尝试回退到 XKB，ScrollLock 无法检测。
- 拖动依赖 KWin 的 `zwp_relative_pointer_manager_v1`；如果该协议不可用，键盘仍能固定停靠和输入，但无法拖动。
- 主题默认跟随系统调色板；首次之后由切换按钮保存。背景本身很暗而系统主题为浅色时，建议切换到深色玻璃。
- “固定”写的是**当前可执行文件路径**的自启动项；安装后如果移动了可执行文件，请重新点一次“固定”。
- 没有实现 Plasma 面板小部件；“固定在任务栏”指窗口停靠在任务栏上方 + 托盘/启动器入口 + 自启动。

## 许可证

本仓库的应用代码以 **MIT License** 发布，详见 [LICENSE](LICENSE)。

第三方内容：

- `protocols/fake-input.xml` 及其生成的绑定来自 KDE `plasma-wayland-protocols`，许可为 LGPL-2.1-or-later；
- `protocols/ext-background-effect-v1.xml` 及其生成的绑定来自 `wayland-protocols`，许可为 MIT；
- `protocols/relative-pointer-unstable-v1.xml` 及其生成的绑定来自 `wayland-protocols`，许可为 MIT；
- `kwin-effect/` 是从 [liquid-de/liquid-glass-kwin-effect-dock-demo](https://github.com/liquid-de/liquid-glass-kwin-effect-dock-demo) 适配的 KWin 合成器效果组件，按 **GPL-3.0-or-later** 发布，详见 [kwin-effect/LICENSE](kwin-effect/LICENSE) 和 [kwin-effect/README.md](kwin-effect/README.md)；它与 MIT 应用代码分开构建和安装；
- 运行期动态链接 KDE LayerShellQt（LGPL）。
