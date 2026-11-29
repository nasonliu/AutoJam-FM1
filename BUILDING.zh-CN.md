# 为 M-VAVE FM-1 构建 AutoJam FM-1

[简体中文](BUILDING.zh-CN.md) · [English](BUILDING.md)

本仓库仅用于构建 FM-1 的固件。主机端测试属于开发工具，并非受支持的应用平台。

构建将在 `build/` 目录下生成三个文件：

| 文件 | 用途 |
| --- | --- |
| `felucca.bin` | 固件应用程序 |
| `loader/ota.bin` | 更新加载程序 (update loader) |
| `AutoJam-FM1.fwsc` | 可安装包 (app + loader) |

## 获取源码

本项目包含两个 git 子模块：六个引擎 (`firmware/engines/`, [Felucca-Engines](https://github.com/hugelton/Felucca-Engines), MIT) 以及硬件层 (`firmware/bsp/`, [felucca-bsp](https://github.com/hugelton/felucca-bsp), MPL-2.0)，因此请使用 `--recurse-submodules` 进行克隆：

```
git clone --recurse-submodules https://github.com/nasonliu/AutoJam-FM1.git
```

在没有使用该命令进行的克隆中，请运行一次 `git submodule update --init`。GitHub 的 "Download ZIP" 以及其为 release 添加的源码压缩包会使 `firmware/engines/` 和 `firmware/bsp/` 保持为空；每个 release 还包含一个 `AutoJam-FM1_743-source.tar.gz`，其中包含了包含子模块文件的完整源码。当这些目录缺失时，构建会因 "firmware/engines is empty" 或 "firmware/bsp is empty" 而停止。

## 构建环境（macOS）

- 带有 Pillow 和 fontTools 的 Python 3：`pip3 install Pillow fonttools`（UI 字体和图标会在构建时进行栅格化）
- Docker Desktop。杰理（JieLi）工具链仅支持 Linux x86-64；构建过程会在 `linux/amd64` `debian:bookworm-slim` 容器中运行每个工具（在 Apple silicon 上使用 Rosetta）。请将源码树保存在 Docker 可以共享的文件夹中，例如 `/Users` 目录下。
- 杰理 Linux 工具链（针对 pi32v2 的 clang 4.0.1，来自杰理的软件包服务器）：

  ```
  tools/get_toolchain.sh            # 安装至 ~/.jieli/toolchain
  ```

- 杰理 AC79 SDK (Apache-2.0)。本软件包使用了其中的三个文件（`cpu/wl82/tools/uboot.boot`、`cfg_tool.bin`、`cfg/eq_cfg_hw.bin`）；它们不属于本源码树。

  ```
  git clone --depth 1 --branch AC79NN_SDK_V1.2.1_2023-12-13 \
      https://gitee.com/Jieli-Tech/fw-AC79_AIoT_SDK.git ~/fw-AC79_AIoT_SDK
  ```

- Node.js（可选，用于 Web 测试）。
- Emscripten（可选，`emcc`：浏览器演示程序，位于 `web/emu/`）。

在 Linux x86-64 上，工具链可以原生运行，无需 Docker。

## Build

```
./build.sh
```

`JIELI_TOOLCHAIN` 和 `AC79_SDK` 会覆盖默认路径
(`~/.jieli/toolchain`, `~/fw-AC79_AIoT_SDK`)。

对于 AutoJam v1.5.0，请使用上述简单的 `./build.sh` 命令。它会生成设备标识 `FM-1_743`。固定的 BSP 和引擎可以原封不动地检出。AutoJam 在 `firmware/hal/fm1_input.h` 中的 MPL-2.0 输入驱动叠加层（overlay）会将 LED 包络与传输时钟同步。

编译选项（环境，`0` 或 `1`；默认值位于 `firmware/src/felucca.c`、`core.h` 和 `icons.c`）：

| Flag | Default | |
| --- | --- | --- |
| `FELUCCA_FLASH` | 1 | Flash 中的设置、预设和工程 |
| `FELUCCA_OTA` | 1 | 更新入口（需要 `FELUCCA_FLASH`） |
| `FELUCCA_CDC` | 1 | USB 串口控制台 |
| `FELUCCA_CDC_DEFAULT` | 1 | `0`: 控制台已构建但启动时未包含在 USB 中（表现为 MENU > USB SERIAL OFF） |
| `FELUCCA_UAC` | 1 | USB 音频输入（主输出，立体声，44.1 或 48 kHz） |
| `FELUCCA_UAC_48K` | 1 | `0`: 仅支持 44.1 kHz 的 USB 音频输入，适用于 1.0.5.2 及以下版本 (`firmware/bsp/chip/usb.c`) |
| `FELUCCA_UAC_AS_FIRST` | 1 | 音频控制报头将音频流接口列在 MIDI 接口之前，以便旧版 macOS（最高至 15）的 USB 音频驱动能够识别；`0`: 与 1.0 到 1.5 版本字节级一致 (`firmware/bsp/chip/usb.c`) |
| `FELUCCA_UAC_MIDI_LAST` | 1 | 音频流接口紧跟在音频控制之后，MIDI 放在最后（#67: 当 MIDI 为接口 1 时，macOS 13 到 15 不显示音频设备）。它取代了 `FELUCCA_UAC_AS_FIRST`；`0`: 与 1.5.1 到 1.8 版本的布局一致 (`firmware/bsp/chip/usb.c`) |
| `FELUCCA_CPU2` | 1 | 构建第二个核心（MENU > SYSTEM > 2ND CORE，默认 OFF）；`0`: 不包含该部分，使用 1.6 的单核代码和 RAM (`firmware/bsp/chip/fm1_cpu1.h`, `firmware/src/fx.c`) |
| `FELUCCA_UART` | 1 | TRS MIDI IN |
| `FELUCCA_SLICE` | 1 | SLICE 引擎 |
| `FELUCCA_ICONS` | 1 | 旋钮卡片上的参数图标 |
| `FELUCCA_FM4` | 0 | 已弃用的 DIGITAL 引擎（4 算子 FM），而非其 FM6 转换版本 |
| `FELUCCA_ADPCM` | 0 | ADPCM 引擎（引擎 14，`firmware/src/eng_adpcm.c`）：保留在代码树中，但默认不构建。在 FM-1 上，其其中一个声部消耗约等于三个 ANALOG 声部的资源（单个 Part 上的 8 个声部：占用 54% CPU，而 ANALOG 仅占 17%；在全部四个 Part 上音频会掉线）；具体数值见 `eng_adpcm.c` |

`FELUCCA_USB_LAYOUT` (`0` 到 `3`，默认 `0`) 用于选择其他 USB 描述符布局进行测试；参见 `firmware/bsp/chip/usb.c`。

## Samples

SAMPLE 引擎使用的 CC0 乐器采样位于 `assets/samples-cc0/`（来自 Versilian Studios，参见其中的 `ATTRIBUTION.txt`）。`tools/fetch_cc0.py` 会从源仓库重新下载它们。如果没有该文件夹，编译仍然可以工作，但 SAMPLE 引擎中将没有乐器集，SLICE 中也没有 PIANO（PIANO 乐器集的中央 C）：它们会改为在音高处播放纯正弦波，且屏幕显示 NO SAMPLE。

## Browser demo

```
./build.sh
web/emu/build.sh
python3 -m http.server -d build/emu 8790     # open http://localhost:8790/
```

`web/emu/felucca_web.c` 构建固件源码的方式与 host 测试一致，针对的是模拟的 FM-1，并且
Emscripten 会将其编译为 WebAssembly (`build/emu/felucca.wasm`，包含 `index.html`、`worklet.js` 以及 `fonts/` 目录下的字体)。
这是一个演示版本：该页面将 Flash 的存储扇区（projects, user presets, settings）保留在浏览器中；USB (audio, MIDI out, the editor, updates)、TRS MIDI 以及用户采样槽位（sample slots）并未进行模拟。其构建版本已发布在网站上：
<https://hugelton.github.io/Felucca/webapp/try/>。

## Tests

```
tests/run_tests.sh
```

运行固件的主机端单元测试和回归测试，并且在安装程序/编辑器测试（配合 Node.js）以及浏览器演示测试（配合 Emscripten）中执行。请在 `./build.sh` 之后运行它（它使用 `build/` 目录，并且需要像构建时一样设置 `AC79_SDK`）。测试套件涵盖了闪存存储、用户预设、各种格式的项目、备份、按键与旋钮、MIDI（USB、TRS、时钟、控制）、USB 音频、更新入口与加载器、命令行安装程序、UI（针对桩函数的真实绘图代码：每个调色板中的每个屏幕都会进行渲染，并检查文本是否被裁剪或重叠；PNG 文件存放在 `build/ui_new/` 中）、每个引擎（DRUM、NOISE、PHYS、FM6、SLICE 以及 DIGITAL 转换）、和弦键、调制矩阵、FX 层、混响、SLICER 和摇摆（swing）。如果 `DAISYSP` 指向 DaisySP 的检出目录，则会对 PHYS 模型与其浮点原始版本进行比较；否则该测试将被跳过。同样地，如果 `SNES_SPC` 指向 snes_spc 0.9.0 的检出目录，则 ADPCM 引擎的声音将与 `SPC_DSP.cpp` 进行逐样本比较（`tests/adpcm_ref.cpp`，需要 `c++`）；否则将运行其余的 ADPCM 测试。Felucca-Engines 自身的测试（`firmware/engines/tests/run.sh`）也会运行，其独立的 Host 会再次使用 Felucca 的表格针对相同的黄金渲染图进行构建。

回归测试套件 (`tests/regress.c`) 会渲染每个引擎和预设，并将每个渲染结果的哈希值与 `tests/golden.txt` 进行比较；它还会检查电平、声部和 CPU 开销 (`tests/cpu_baseline.txt`, `tests/target_budget.txt`)。在对声音进行预期更改后，通过 `GOLDEN_UPDATE=1 sh tests/run_tests.sh` 可以重写哈希值；`BUDGET_UPDATE=1` 对开销文件执行同样的操作。

## Install

从 [AutoJam v1.5.0 release](https://github.com/nasonliu/AutoJam-FM1/releases/tag/v1.5.0) 下载 **AutoJam-FM1_743.fwsc**。在已运行 AutoJam 且其 USB updater 处于活动状态的设备上，停止播放并保存会话，通过 USB 连接，然后在源码目录中运行以下命令。为安装程序提供下载文件的路径。重启后，最后一个命令应报告 `FM-1_743 [running]`。

```sh
python3 -m pip install mido python-rtmidi
python3 tools/fm1_install.py --info
python3 tools/fm1_install.py /path/to/AutoJam-FM1_743.fwsc
python3 tools/fm1_install.py --info
```

对于本地构建的软件包，请使用 `build/AutoJam-FM1.fwsc`。对于原厂设备或其他自定义固件，请先遵循该固件的迁移说明。

或者，若要通过 Web 安装程序安装您自己的构建版本，请在本地复制该网站并从 `localhost` 打开
（Web MIDI 需要安全上下文）：

```
python3 web/make_site.py build/AutoJam-FM1.fwsc dev /tmp/felucca-site
cd /tmp/felucca-site && python3 -m http.server 8000
# open http://localhost:8000/webapp/installer/
```

安装固件的风险由您自行承担。如果安装失败导致 FM-1 无法启动，则需要使用 [FM-1-transporter](https://github.com/kurogedelic/FM-1-transporter) 进行恢复。
