# Felucca 许可协议

[简体中文](LICENSING.zh-CN.md) · [English](LICENSING.md)

Felucca 是自由软件，仅基于 GNU 通用公共许可协议第 3 版 (`GPL-3.0-only`，全文见 `LICENSE`) 进行授权。这涵盖了代码及其自身的资源。一些捆绑或移植的部分保留其各自的许可；它们列在下方，其许可文本位于 `LICENSES/` 中。

Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments

## 什么是 GPL-3.0-only

此目录树中所有带有 `SPDX-License-Identifier: GPL-3.0-only` 头部信息的文件的范围包括：

- 固件：`firmware/`（应用、更新加载器、`firmware/hal/`；不包括 `firmware/engines/`，MIT 协议，也不包括 `firmware/bsp/`，MPL-2.0：见下文）
- 构建脚本与工具：`build.sh`, `tools/`（不包括 `tools/gen_waves.py`，即 Hügelton Sample Pack：CC0 1.0，见下文）
- Web 页面（安装程序、编辑器、浏览器模拟器 `web/emu/`）及其测试：`web/`（不包括 Fukiai 和 DotGothic16 字体，见下文）
- 主机测试：`tests/`

有四个源文件是移植版本，并保留了其原始文件的许可：
`firmware/src/phys_dsp.c` (DaisySP, MIT), `firmware/src/phys_symp.c` (Rings, MIT),
`firmware/src/fm6_core.c` (msfa, Apache-2.0) 以及 `firmware/src/adpcm_dsp.c` (snes_spc, LGPL-2.1-or-later；仅在 `FELUCCA_ADPCM=1` 时构建，而非默认构建)。使用这些文件构建的固件作为一个整体属于 GPL-3.0-only。

六个引擎及其共享的代码受 MIT 协议保护，而非 GPL。它们是 Hügelton Instruments 的原创工作，存在于其独立的仓库 Felucca-Engines (<https://github.com/hugelton/Felucca-Engines>) 中，并作为 git 子模块 `firmware/engines/` 包含在此处：包括 ANALOG, LOFI, TRIO, WHEEL, NOISE 和 PHASE 引擎 (`eng_analog.c`, `eng_lofi.c`, `eng_trio.c`, `eng_wheel.c`, `eng_noise.c`, `eng_phase.c`)，引擎接口 (`felucca_engine.h`)，共享的 DSP 辅助函数 (`dsp.c`) 以及它们的查找表生成器 (`SPDX-License-Identifier: MIT`, `firmware/engines/LICENSE`, 还有 `LICENSES/MIT-Felucca-Engines.txt`)。使用这些文件构建的固件作为一个整体属于 GPL-3.0-only。Felucca 的完整源码包含该子模块：请使用 `--recurse-submodules` 进行克隆，并在分享源码时将其与其余部分一并提供。每个发布版本还提供 `felucca-X.Y.Z-source.tar.gz`，即包含子模块文件的完整源码（GitHub 自身的源码存档会将子模块留空）。

硬件层（芯片：时钟、中断、保护机制、Flash、USB、更新入口、第二核心、启动入口和 libc；以及 FM-1 的板级代码：按键、LED、音频、显示、ADC）是 felucca-bsp (<https://github.com/hugelton/felucca-bsp>)，作为 git 子模块 `firmware/bsp/` 包含在内，遵循 Mozilla Public License 2.0 (`SPDX-License-Identifier: MPL-2.0`, `firmware/bsp/LICENSE`, 还有 `LICENSES/MPL-2.0-felucca-bsp.txt`; 其作者和来源见 `firmware/bsp/NOTICE`)。Felucca 使用其自身的代码构建 `firmware/bsp/chip/` 和 `firmware/bsp/boards/fm1/`；`firmware/hal/fm1_uart.h` (GPL-3.0-only) 是 Felucca 自有的，并被用以替代 BSP 中的版本。AFTERTOUCH 的按键读取代码 `firmware/src/keytouch.{c,h}` 同样属于 MPL-2.0：它是 charlesvestal 的 fm1-base (<https://github.com/charlesvestal/fm1-base>, `lib/sense.c`, `lib/touch.c`, MPL-2.0) 的移植版本。使用这些代码构建的固件整体上属于 GPL-3.0-only；MPL 文件保持为 MPL-2.0，且它们的源码与引擎的源码一样，都是 Felucca 完整源码的一部分。

您可以在 GPL 协议下使用、研究、修改和分享 Felucca。如果您分发 Felucca 或其衍生的固件，您必须同时根据相同的许可证向接收者提供其完整的对应源代码。这包括内置了修改版 Felucca 的设备。

## Hügelton Instruments 的原创工作

本仓库中所有内容均由 Hügelton Instruments (Leo Kuroshita) 完成：

| 内容 | 许可证 | 位置 |
| --- | --- | --- |
| Felucca: 固件、工具、网页、测试 | GPL-3.0-only | `LICENSE` |
| DRUM 声部与鼓组 | GPL-3.0-only | `firmware/src/drum_voice.c`, `firmware/src/eng_drum.c` |
| Hügelton 采样包：Felucca 的鼓声，由 `tools/gen_waves.py` 生成，SLICE 引擎的 BREAK 声部即基于此构建；包含该脚本及其生成的音频 | CC0 1.0 (<https://creativecommons.org/publicdomain/zero/1.0/>) | `tools/gen_waves.py` |
| 控制面板图片 | GPL-3.0-only | `docs/controls.jpg` |
| Fukiai 图标字体 (<https://github.com/hugelton/Fukiai>): 固件的图标（在构建时由 `tools/gen_aa_icons.py` 进行光栅化处理）以及 Web 编辑器的图标 | MIT | `web/fukiai.ttf`, `LICENSES/MIT-Fukiai.txt`, `web/FUKIAI-LICENSE.txt` |
| ANALOG, LOFI, TRIO, WHEEL, NOISE 和 PHASE 引擎，引擎接口以及共享的 DSP 辅助函数：Felucca-Engines (<https://github.com/hugelton/Felucca-Engines>) | MIT | `firmware/engines/`, `LICENSES/MIT-Felucca-Engines.txt` |

## 第三方材料

| 内容 | 许可证 | 位置 |
| --- | --- | --- |
| 由 The Inter Project Authors 提供的 Inter Tight 字体：用于 UI 文本，在构建时光栅化到固件中 (`tools/gen_aa_font.py`；生成的表格不作为字体提供，且该字体未声明保留字体名称) | SIL OFL 1.1 | `assets/fonts/InterTight[wght].ttf`, `LICENSES/OFL-InterTight.txt` (同时也包含 `assets/fonts/OFL.txt`) |
| Instrument samples (Versilian Studios VSCO-2 Community Edition, VCSL)：SAMPLE 采样集，以及 SLICE 引擎的 PIANO（PIANO 采样集的中央 C） | CC0 1.0 | `assets/samples-cc0/`，来源信息见其中的 `ATTRIBUTION.txt` |
| 由 Electrosmith, Corp 和 Emilie Gillet 提供的 DaisySP (<https://github.com/electro-smith/DaisySP>)：PHYS 引擎的模态模型 (modal models)、弦模型 (string models) 和谐振器 (resonator)，已移植到定点运算 | MIT | `firmware/src/phys_dsp.c`, `LICENSES/MIT-DaisySP.txt` |
| 由 Emilie Gillet 提供的 Rings (<https://github.com/pichenettes/eurorack>)：PHYS 引擎的共振弦 (sympathetic strings)，已移植到定点运算 | MIT | `firmware/src/phys_symp.c`, `LICENSES/MIT-Rings.txt` |
| 由 Shay Green 提供的 snes_spc 0.9.0 (<http://www.slack.net/~ant/>)：ADPCM 引擎的 DSP（BRR 解码、高斯插值、ADSR 和 GAIN 包络、噪声、回声和 FIR），由 ugotworms 以逐个音轨的方式移植到 C 语言；`tools/gen_adpcm.py` 的 BRR 解码器遵循其 `decode_brr`。仅在启用 `FELUCCA_ADPCM=1` 时构建（默认关闭） | LGPL-2.1-or-later | `firmware/src/adpcm_dsp.c`, `LICENSES/LGPL-2.1-snes_spc.txt` |
| 由 Google Inc. 和 Pascal Gauthier 提供的 msfa，源自 Dexed (<https://github.com/asb2m10/dexed>)：FM6 引擎的合成算法，已移植到整数 C 语言（Dexed 本身采用 GPL-3.0 协议；仅使用了 msfa；FM6 出厂预置音色属于 Felucca 自有） | Apache-2.0 | `firmware/src/fm6_core.c`, `LICENSES/Apache-2.0-msfa.txt` |
| 由 Tony Gies 提供的 klattsch (<https://github.com/tgies/klattsch>)：VOICE 引擎的设计参考；未复制任何代码。共振峰 (Formant) 数据来自 Klatt (1980) / Hillenbrand et al. (1995) | MIT (klattsch) | 仅作致谢 |
| 由 charlesvestal 提供的 X0X (<https://github.com/charlesvestal/fm1-x0x>)，Felucca 的一个分支：浏览器模拟器的设计（worklet、由其音频驱动的设备时钟、导出项）；其文件在头部已注明出处 | GPL-3.0 | `web/emu/` |
| 第二个核心：由 keremimo 提供的 Melodee's (<https://github.com/keremimo/melodee>)，经协议允许包含在 felucca-bsp 中并采用 MPL-2.0 协议，采用了 charlesvestal 的开头和 API (X0X, <https://github.com/charlesvestal/fm1-x0x>) | MPL-2.0 | `firmware/bsp/chip/fm1_cpu1.{h,S}`, `firmware/bsp/NOTICE` |
| 跨越两个核心的部分拆分、其测量以及继 Jangada 之后的加固，由 zednaked 提供 (<https://github.com/zednaked/jangada>)；在其文件中已注明出处 | GPL-3.0 | `firmware/src/fx.c`, `tests/c1_host.h`, `tests/dualcore_test.c` |
| 由 The DotGothic16 Project Authors 提供的 DotGothic16 字体 (<https://github.com/fontworks-fonts/DotGothic16>)：浏览器模拟器的旋钮标签 (knob labels)，随其页面一同提供（已裁剪为可打印的 ASCII；该字体未声明保留字体名称） | SIL OFL 1.1 | `web/emu/fonts/DotGothic16-subset.woff`, `LICENSES/OFL-DotGothic16.txt` (同时也包含 `web/emu/fonts/OFL.txt`) |
| 由炬芯科技 (JieLi Technology) 提供的 JieLi AC79 SDK：其三个文件会进入每个 `.fwsc` 包（见下文）；本目录树中不包含这些文件 | Apache-2.0 | `LICENSES/Apache-2.0.txt` |

在设备上，长按 HOME > ABOUT 可打开信息屏幕；旋转 PRESETS 旋钮可滚动进入 CREDITS，这里列出了作者、许可和源码 URL 的简短列表。

## packages 中的 JieLi SDK 文件 (Apache-2.0)

由 `tools/build.py`（配合 `tools/fm1pkg_make.py` 使用；这是 Web 安装程序所安装的包）生成的 `.fwsc` 包包含来自杰理 AC79 SDK (<https://gitee.com/Jieli-Tech/fw-AC79_AIoT_SDK>, `cpu/wl82/tools/`) 的三个未经修改的文件。它们在构建时从您的 SDK 检出目录中读取（参见 BUILDING.md）；此树结构中不包含任何 SDK 文件。

| 包中的文件 | 说明 |
| --- | --- |
| `uboot.boot` | 第一阶段引导加载程序 (SPL) |
| `cfg_tool.bin` | 芯片配置块 |
| `eq_cfg_hw.bin` | 默认硬件 EQ 表 |

它们根据 Apache License, Version 2.0 (`LICENSES/Apache-2.0.txt`) 进行授权，而非 GPL，其版权归杰理科技所有。该 SDK 没有 NOTICE 文件。Apache-2.0 文件可以与 GPL-3.0 代码一起分发；Felucca 本身保持仅限 GPL-3.0。

每个包的分发版本都随附了许可文本：发布文件夹 (`tools/build.py --release`) 和站点 (`web/make_site.py`，位于 `firmware/` 中的包旁边，并从安装程序页面链接)。

## 无厂商材料

Felucca 不包含任何 M-VAVE 的材料。固件未链接任何厂商代码，也不包含任何厂商数据，且包中仅包含 Feluca 和上述三个 SDK 文件。安装程序的 "Return to official firmware" 仅包含官方 V15 和 V16 文件的体积和 SHA-256：您需要选择自己下载的官方固件文件，它将在您的浏览器中进行校验并安装，绝不会被上传或重新分发。

## 贡献

欢迎在仅限 GPL-3.0 的条件下进行贡献。对六个引擎及其共享代码 (`firmware/engines/`) 的更改将提交至 Felucca-Engines 仓库，采用 MIT 许可协议。

## 商标

"Felucca" 和 "Hügelton Instruments" 是 Hügelton Instruments 的名称。

"M-VAVE" 和 "FM-1" 是其各自所有者的商标。Felucca 是运行在 FM-1 硬件上的独立固件。它与这些所有者没有附属、背书或支持关系。

## 无线电

Felucca 绝不会启用硬件的蓝牙 / Wi-Fi 无线电功能。
