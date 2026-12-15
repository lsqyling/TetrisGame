# TETRIS · 方块远征

经典俄罗斯方块的全面重构：**C++20 负责规则、音频混音与像素渲染，Qt 6.8 QML 只负责布局、按钮和过渡动画**。

<p>
  <img src="https://img.shields.io/badge/Qt-6.8-41CD52" alt="Qt 6.8">
  <img src="https://img.shields.io/badge/C%2B%2B-20-00599C" alt="C++20">
  <img src="https://img.shields.io/badge/CMake-3.25%2B-064F8C" alt="CMake 3.25+">
  <img src="https://img.shields.io/badge/tests-36%20passing-2EA44F" alt="Tests">
</p>

![方块远征 · 准备界面](docs/screenshots/ready.png)

![方块远征 · 游戏进行中](docs/screenshots/gameplay.png)

---

## 这次重构解决了什么

| 目标 | 交付 |
|---|---|
| **UI** | 「霓虹深夜 / 玻璃卡片」主题：三栏布局、定制标题与色彩系统、立体方块、幽灵落点、消行流光、暂停 / 开始 / 通关 / 结束遮罩、状态胶囊 Toast、悬停与按压缩放。窗口固定 1200×810，兼顾 1080p@125% 缩放。 |
| **玩法与声音** | 7-bag、完整 SRS 墙踢（顺/逆时针）、暂存、三块预览、幽灵、500ms 锁定延迟与 15 次重置上限、DAS/ARR、连击与 Back-to-Back；**15 关 × 10 行速度曲线，150 行通关**。8-bit 芯片音效，三首可切换经典主题，BGM / SFX 独立音量滑杆。 |
| **性能** | 棋盘与预览从 1000+ 个 QML 矩形 / Canvas 定时刷新，重构为 **一个 C++ 自绘 `BoardView`**；背景改为无定时器的 C++ 静态绘制。固定数组 + 查表旋转/碰撞、每帧只发一次绘制信号、音频全部预渲染并单流混音。 |

---

## 快速开始

**依赖：** Qt 6.8+（Quick、Multimedia、Test）、CMake 3.25+、支持 C++20 的 MSVC 2022。

```powershell
# 配置（本项目默认会尝试 D:/dev/tools/Qt/6.8.3/msvc2022_64，其它路径请传入 CMAKE_PREFIX_PATH）
cmake -S . -B out/build -G "Visual Studio 17 2022" -A x64 `
  -DCMAKE_PREFIX_PATH=D:/dev/tools/Qt/6.8.3/msvc2022_64

# 编译（默认会执行 windeployqt，把 Qt 运行时部署到可执行文件旁）
cmake --build out/build --config Release

# 运行
.\out\build\Release\TetrisGame.exe

# 运行全部测试（规则、音效合成、GameEngine 桥接、吞吐基准）
ctest --test-dir out/build -C Release --output-on-failure
```

> 上面的 `out/build` 使用 **Visual Studio** 生成器，不会生成 `compile_commands.json`。需要 Neovim / clangd 索引时请按下面的 Ninja 目录单独配置一次。

- 只想构建、不部署运行时：配置时加 `-DTETRIS_DEPLOY_QT_RUNTIME=OFF`。
- 命令行冒烟 / 截图验证：

```powershell
.\out\build\Release\TetrisGame.exe --smoke-test --screenshot artifacts\ready.png
```

- **开发 / UI 自动化时请保持安静**：先设置 `TETRIS_QA_VOLUME=0.02` 再启动。它只缩放真实输出增益到 2%，不改变界面显示的滑杆值，也不会写入用户设置。正常游玩不要设置该变量。

```powershell
$env:TETRIS_QA_VOLUME = "0.02"
.\out\build\Release\TetrisGame.exe
```

### Neovim / clangd 索引（compile_commands.json）

[CMakeLists.txt](CMakeLists.txt) 已设置 `CMAKE_EXPORT_COMPILE_COMMANDS=ON`，使用 **Ninja**（或 Makefile）生成器配置时会自动在构建目录生成 `compile_commands.json`，无需手动传 `-DCMAKE_EXPORT_COMPILE_COMMANDS=ON`。Visual Studio 生成器不支持该文件，需要 clangd 索引时请使用独立的 Ninja 目录：

```powershell
# 在 “x64 Native Tools Command Prompt for VS 2022” 中执行
cmake -S . -B out/nvim-build -G Ninja -DCMAKE_BUILD_TYPE=Release `
  -DCMAKE_PREFIX_PATH=D:/dev/tools/Qt/6.8.3/msvc2022_64 `
  -DTETRIS_DEPLOY_QT_RUNTIME=OFF
cmake --build out/nvim-build
```

仓库中的 [.clangd](.clangd) 指向 `out/nvim-build` 的编译数据库。clangd 会据此在后台建立并缓存项目索引；之后用 Neovim 打开 C++ 文件即可使用 `gd` 定义跳转、`gr` 引用列表、`K` 悬浮文档和补全。已有 Neovim 会话时执行 `:LspRestart` 重新加载；以后新增源文件或改 CMake 后，重新运行 `cmake --build out/nvim-build` 即可刷新编译数据库。

构建完成后，编译数据库位于 `out/nvim-build/compile_commands.json`（启用测试时约 50 个条目，包含应用、核心库、测试和 Qt 生成文件）。在项目根目录用 Neovim 打开任意 C++ 文件后，可用 `:LspInfo` 确认 clangd 已挂载，或在 `src/GameEngine.cpp` 中把光标放到 `begin` 上按 `gd` 验证跨文件跳转。

---

## 操作

| 操作 | 按键 |
|---|---|
| 左右移动（支持长按 DAS / ARR） | `←` `→` / `A` `D` / 旧版 `H` `L` |
| 软降（按住连续下落） | `↓` / `S` / 旧版 `J` |
| 顺时针旋转 | `↑` / `X` / `W` / `Space` |
| 逆时针旋转 | `Z` / `Ctrl` |
| 硬降（落子） | `Enter`（非游戏中时为开始 / 继续） |
| 暂存 HOLD（每次落子限一次） | `C` / `Shift` |
| 暂停 / 继续 | `P` / `Esc` |
| 重新开始 | `R`，或右侧「重新开始」 |
| 背景音乐开关 | `M`，或右上 `BGM` |
| 选择经典主题 | 顶部 `A 货郎` / `B 三套车` / `C 卡林卡`，或 `1` / `2` / `3` |
| 背景音乐 / 音效音量 | 右侧「音量」的两条滑杆（点击、拖动、滚轮均可），0–100% |

游戏开始、暂停、继续、重开、结束都有右侧主按钮和棋盘遮罩按钮；鼠标和键盘焦点切换时会自动释放按住的方向键，避免「粘键」。

---

## 玩法与关卡

### 规则

- **10 × 20** 棋盘，7-bag 洗牌（每 7 个必定各出现一次 I/O/T/S/Z/J/L）。
- **SRS 旋转系统**：完整 JLSTZ / I 双向墙踢表；O 块旋转为空操作。
- **暂存 HOLD + 3 步 NEXT 队列 + 幽灵落点**。
- **锁定延迟 500 ms**，每次落子最多重置 15 次；成功移动 / 旋转才会消耗重置次数。
- **DAS 150 ms / ARR 35 ms**；软降 35 ms/格。全部由 C++ 的 `advance(ms)` 驱动，QML 不处理键盘连发。
- **顶出判定**：新方块生成位置被占用 → 游戏结束；未完成的方块全部落在可见区域之外 → 游戏结束。

### 15 个关卡与通关

- 每消除 10 行升 1 级，最高 15 级；**累计 150 行即通关**（第 15 级从 140 行开始，最后再消 10 行）。
- 第 15 级仍保持合理速度 `70 ms`，不是「瞬间砸死」；前 4 级 1000 → 600 ms 留足熟悉时间。

| 等级 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 | 12 | 13 | 14 | 15 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 重力间隔 (ms) | 1000 | 850 | 720 | 600 | 500 | 410 | 330 | 260 | 200 | 160 | 130 | 105 | 90 | 80 | 70 |

右侧「关卡进度」显示当前等级进度、全程 150 行总进度和「再消 N 行晋级 / 通关」提示；通关后出现「远征完成」结算，不再生成新方块。

### 计分

| 一次消除行数 | 基础分 × 当前等级 |
|---|---|
| 1 / 2 / 3 / 4（TETRIS） | 100 / 300 / 500 / 800 |

- 连续消行（Combo）：每次 +`50 × 连击数 × 等级`；
- Back-to-Back TETRIS：连续两次四行消除，后一次再 ×1.5（即额外 +400 × 等级）；
- 软降每格 +1，硬降每格 +2；消行使用落子瞬间的等级结算；
- 最高分通过 `QSettings` 持久化（`HKCU\Software\YidaoYun\TetrisGame`）。

难度参数集中在 [TetrisCore.h](src/TetrisCore.h) 的常量与 [TetrisCore.cpp](src/TetrisCore.cpp) 的 `kGravityMs` 表，调整时请同步更新规则测试。

---

## 音效与三首经典主题

所有声音都由 [PcmSynth.cpp](src/PcmSynth.cpp) 生成 16-bit / 44.1 kHz PCM，**不依赖任何音频资源文件**。最终以立体声 16-bit 输出到**一个 `QAudioSink`**，由一个自定义 `QIODevice` 做混音：

- 背景音乐按样本游标无缝循环；
- 音效进入独立 voice 队列，最多叠加 8 个 voice，**不会停掉或重启 BGM**；
- 暂停时只是停止喂入音乐层，游标保留；若当时有消行音效仍在收尾，它不会被截断。

### 可切换主题

| 编号 | 名称 | 说明 |
|---|---|---|
| A | 货郎（Korobeiniki） | 最经典的俄罗斯方块主题，A-A-B-A 四段循环，25% 脉冲波主旋律 + 三角波低音 |
| B | 三套车（Troika） | A-B-C 三段，50% 方波主旋律，三连音细节 |
| C | 卡林卡（Kalinka） | 150 BPM 轻快副歌 ×2 + 高音收束，E 小调 |

三首均取自**公版俄罗斯民谣旋律**，由本项目重新编曲、合成；界面顶部可直接点击切换（也支持 `1/2/3`）。选择与音量都会持久化。

### 芯片音效

`旋转` 双音上滑、`暂存` 三连音、`锁定` 低音 tick、`硬降` 三连低音锤击、`单/双/三/四行消除` 递进琶音（四行为 9 音 TETRIS 小号角）、`升级` 七音上行、`游戏结束` 下行动机、`通关` 方波胜利号角。所有素材在 `AudioEngine` 构造时一次性预渲染，事件触发时零合成开销。

### 音量

- `BGM` / `SFX` 两条滑杆分别控制两路增益（0–100%，默认 BGM 70% / SFX 90%），点击、拖动或滚轮修改，实时作用于正在播放的混音；
- `BGM` / `SFX` 胶囊按钮（或 `M`）仍可独立静音 / 恢复；
- 音量与主题选择写入 `QSettings`，下次启动恢复。

---

## 性能重构

| 热点 | 旧实现 | 新实现 |
|---|---|---|
| 棋盘 | 主层/幽灵层各 200 个 `Rectangle`，每格 4 个高光/阴影子矩形 + QML 绑定，每次状态变化逐格调 C++ | **1 个 `BoardView`（`QQuickPaintedItem`）**，`paint()` 一次遍历绘制 200 格、圆角高光、幽灵与消行流光 |
| 幽灵位置 | 每个幽灵格各自调用 `ghostY()`，一次刷新算 200 遍 | 每帧只算 **1 次**，绘制时复用 |
| 预览 | Canvas + 50ms 重复定时器 + QML 形状遍历 + 嵌套 `QVariantList` | C++ 自绘 `PiecePreviewView`，只在 `previewChanged` 重绘 |
| 背景 | Canvas `requestPaint()` 自循环，每帧创建渐变、遍历 80 星 + 6 漂浮块 | C++ 静态 `BackdropView`，**无定时器、无每帧 JS** |
| 规则状态 | 嵌套 `QList<QList<int>>`，矩阵旋转逐帧分配临时结构 | `std::array<uint8_t, 200>`、4×4 位掩码查表、整型计分、栈上事件 |
| QML 计算 | 大量逐格颜色 / 透明度绑定、`stateRevision` 强制重算 | **0 个逐格绑定、0 个 Canvas**；文字和进度值在 C++ 预格式化，QML 只绑定展示 |
| 帧驱动 | 固定重力 `QTimer` + 独立输入处理 | 仅 Playing 时运行单个 16 ms 精度定时器；`advance(ms)` 统一处理重力、DAS/ARR、软降、锁定；暂停停止计时 |
| 音频 | 每次音效即时合成；单个 sink 被 BGM/SFX 来回 stop/start，音效会打断音乐 | 启动时预渲染；BGM 与 SFX 在样本级混音，互不打断 |

**实测**（本机 Release，MSVC 2022，5,004,487 次 `TetrisCore::advance(16ms)`）：

```
TetrisCore::advance benchmark: 5004487 ticks in 0.119 s = 42.08 M ticks/s (747 runs, 8178 locks)
```

复测：`.\out\build\Release\tetris_benchmark.exe`（也会被 CTest 运行，标记为 `benchmark`）。

---

## 测试

```powershell
ctest --test-dir out/build -C Release --output-on-failure
```

三个 CTest 条目全部通过：

1. **`tetris_rules_and_synth`**（[test_tetris.cpp](tests/test_tetris.cpp)）— 规则与 PCM：
   - 7-bag 公平性与固定种子可复现、SRS 形状位掩码完整表、I/T 地板墙踢、O 不旋转；
   - 单 / 双 / 三 / TETRIS 消行计分、连击、B2B、升级阈值、第 150 行通关后停止生成；
   - 硬降 / 软降计分、DAS/ARR、500ms 锁定延迟、HOLD 交换与落子后解锁；
   - 暂停冻结与释放输入、碰撞生成 GameOver、GameOver 后所有操作失效；
   - PCM 长度、静音、过载钳位、四种波形互异且确定性、音乐混音能量与峰值余量。
2. **`tetris_qml_bridge`**（[test_engine.cpp](tests/test_engine.cpp)）— `GameEngine`：
   - Ready 初始化、展示字符串与确认弹层状态；
   - 主按钮「暂停 → 继续」不重开棋局（回归测试）；
   - 开局 / 硬降的 `boardChanged / previewChanged / scoreChanged` 信号；
   - 真实 QTimer 驱动重力前进。
3. **`tetris_core_benchmark`**（[benchmark_tetris.cpp](tests/benchmark_tetris.cpp)）— 固定种子吞吐基准，防止核心规则出现数量级回归。

另外，`--smoke-test` 会加载完整 QML 窗口并收集 `QQmlApplicationEngine::warnings`，任何 QML 警告都会使退出码非零；本次提交前已用 `--smoke-test --screenshot` 验证。

---

## 项目结构

```text
TetrisGame/
├── .clangd                      # clangd / Neovim 使用的 Ninja 编译数据库位置
├── main.cpp                     # 应用入口、音频事件接线、单例/Type 注册、smoke/screenshot
├── CMakeLists.txt               # C++20 核心库 + Qt 应用 + CTest
├── cmake/                       # 编译选项、windeployqt、安装规则
├── src/
│   ├── TetrisCore.h / .cpp      # 纯 C++20 规则核心（无 Qt 依赖，可确定性测试）
│   ├── PcmSynth.h / .cpp        # 纯 C++ PCM 合成器（无 Qt 依赖）
│   ├── GameEngine.h / .cpp      # Qt 对象适配：帧时钟、数值/展示字符串、事件信号
│   ├── AudioEngine.h / .cpp     # 三首 BGM、SFX、单流混音、音量/主题持久化
│   └── RenderViews.h / .cpp     # BoardView / PiecePreviewView / BackdropView
├── qml/
│   ├── Main.qml                 # 无边框窗口、焦点、按键生命周期、窗口按钮
│   ├── pages/GamePage.qml       # 三栏布局、Toast、整体装配
│   ├── basic/TetrisConfig.qml   # 设计令牌（颜色 / 字体 / 尺寸）
│   └── components/              # 卡片、按钮、滑杆、主题选择、各面板、覆盖层
├── tests/                       # QtTest 规则/合成器/桥接测试 + benchmark
└── docs/screenshots/            # 最新界面截图
```

### 分层原则

```
┌────────────────────────────────────────────────────────────┐
│ TetrisCore (纯 C++)                                        │
│  棋盘 / 7-bag / SRS / HOLD / 锁定 / 计分 / 关卡 / 通关       │
└───────────────▲──────────────────────────────┬─────────────┘
                │ advance(ms) / 输入            │ 事件
┌───────────────┴──────────────────────────────▼─────────────┐
│ GameEngine (Qt Core)                                       │
│  16ms 帧时钟 / 事件派发 / 展示字符串 / QSettings 最高分      │
└───────┬─────────────────────┬────────────────┬─────────────┘
        │ boardChanged 等      │ 音频事件        │ 属性 / 展示字符串
┌───────▼────────────┐ ┌──────▼──────────┐ ┌───▼─────────────┐
│ RenderViews (C++)  │ │ AudioEngine (C++)│ │ QML (布局/交互)  │
│ Board / Preview    │ │ 单 sink 混音      │ │ 卡片/按钮/滑杆    │
└────────────────────┘ └─────────────────┘ └─────────────────┘
```

- **不再使用 `stateRevision` 逐格强制重算**：棋盘只在 `boardChanged` 时重绘，预览只在 `previewChanged` 时重绘；分数、等级、进度分别用独立信号，避免无关绑定一起失效。
- QML 通过 `qmlRegisterSingletonInstance("GameBackend", 1, 0, ...)` 访问 C++ 对象，不依赖 `setContextProperty`。
- `TetrisCore` 与 `PcmSynth` 为零 Qt 依赖静态库，因此测试可在毫秒级跑完，也方便未来复用到其它前端。
- 旧的 `index.html` 浏览器原型已移除：规则/界面已全面演进，保留一份不同步的实现只会误导使用者。
- 构建产物不再入库：`.gitignore` 忽略 `out/`、`build/`、`artifacts/` 等目录，旧 `build/` 的跟踪缓存已清理。

---

## 许可

MIT License — Copyright (c) 2026 lsqyling
