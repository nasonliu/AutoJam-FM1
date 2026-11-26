# 致谢

[简体中文](CREDITS.zh-CN.md) · [English](CREDITS.md)

Felucca 是 Leo Kuroshita ([@kurogedelic](https://github.com/kurogedelic), [Hügelton Instruments](https://hugelton.com)) 的作品。它使用了以下工作并对此表示感谢；每一项工作都保留其各自的许可（参见 [LICENSE](LICENSE), [LICENSING.md](LICENSING.md) 和 [LICENSES/](LICENSES/)）。

- **[Hügelton Instruments](https://hugelton.com)** (Leo Kuroshita, [@kurogedelic](https://github.com/kurogedelic)):
  Felucca 本身；DRUM 声音与鼓组；Hügelton Sample Pack（鼓采样，CC0 1.0）；[Fukiai](https://github.com/hugelton/Fukiai) 图标字体 ([MIT](LICENSES/MIT-Fukiai.txt))；ANALOG, LOFI, TRIO, WHEEL, NOISE 和 PHASE 引擎
  ([Felucca-Engines](https://github.com/hugelton/Felucca-Engines), [MIT](LICENSES/MIT-Felucca-Engines.txt))
- 字体：由 The Inter Project Authors 开发的 [Inter Tight](https://github.com/rsms/inter-tight)，[SIL OFL 1.1](LICENSES/OFL-InterTight.txt)；
  浏览器模拟器的标签：由 The DotGothic16 Project Authors 开发的 [DotGothic16](https://github.com/fontworks-fonts/DotGothic16)，[SIL OFL 1.1](LICENSES/OFL-DotGothic16.txt)
- 采样：[Versilian Studios](https://versilian-studios.com/) [VSCO-2 Community Edition](https://github.com/sgossner/VSCO-2-CE) 与 [VCSL](https://github.com/sgossner/VCSL)，CC0 1.0：SAMPLE 集，以及 SLICE 的 PIANO 和 PIANO HD（[归属说明](assets/samples-cc0/ATTRIBUTION.txt)）
- VOICE 引擎：参考 Tony Gies 开发的 [klattsch](https://github.com/tgies/klattsch) (MIT)；共振峰数据来自 Klatt (1980) 和 Hillenbrand et al. (1995)
- PHYS 引擎：从 Electrosmith 与 Emilie Gillet 开发的 [DaisySP](https://github.com/electro-smith/DaisySP) ([MIT](LICENSES/MIT-DaisySP.txt)) 以及 Emilie Gillet 的 [eurorack](https://github.com/pichenettes/eurorack) 代码 ([MIT](LICENSES/MIT-Rings.txt)) 移植的模型
- FM6 引擎：来自 Google Inc. 与 Pascal Gauthier 开发的 [Dexed](https://github.com/asb2m10/dexed) 的 msfa ([Apache-2.0](LICENSES/Apache-2.0-msfa.txt))
- ADPCM 引擎（保留在代码树中，默认关闭：`FELUCCA_ADPCM=1`）：其 DSP 来自 Shay Green 开发的 snes_spc ([LGPL-2.1-or-later](LICENSES/LGPL-2.1-snes_spc.txt))，由 [ugotworms](https://github.com/ugotworms) 移植 (#172)
- 硬件层：[felucca-bsp](https://github.com/hugelton/felucca-bsp) ([MPL-2.0](LICENSES/MPL-2.0-felucca-bsp.txt))，由 [charlesvestal](https://github.com/charlesvestal) 和 [keremimo](https://github.com/keremimo) 维护；其作者信息见 `firmware/bsp/NOTICE`
- 第二核心：由 [keremimo](https://github.com/keremimo) 开发的 [Melodee](https://github.com/keremimo/melodee)，采用了 [charlesvestal](https://github.com/charlesvestal) 开发的 [X0X](https://github.com/charlesvestal/fm1-x0x) 的启动与 API（位于 felucca-bsp 中）；其部件拆分、测量与加固参考了 [zednaked](https://github.com/zednaked) 开发的 [Jangada](https://github.com/zednaked/jangada) (GPL-3.0)
- AFTERTOUCH 的键压力：参考 [charlesvestal](https://github.com/charlesvestal) 开发的 [fm1-base](https://github.com/charlesvestal/fm1-base) ([MPL-2.0](LICENSES/MPL-2.0-felucca-bsp.txt); `firmware/src/keytouch.{c,h}`)
- 浏览器模拟器：参考 [charlesvestal](https://github.com/charlesvestal) 开发的 [X0X](https://github.com/charlesvestal/fm1-x0x) (GPL-3.0)，这是一个 Felucca 的分支，其浏览器构建版本为开发提供了参考
- 包格式与启动文件：[JieLi AC79 SDK](https://gitee.com/Jieli-Tech/fw-AC79_AIoT_SDK) ([Apache-2.0](LICENSES/Apache-2.0.txt); 其三个文件存在于每个包中，但不在本代码树中)
- 贡献者：[keremimo](https://github.com/keremimo) (白键音阶, #2)，[ChanceTheMaker](https://github.com/ChanceTheMaker)
  (TRS MIDI, bend, sustain 与 clock, palettes, favourites, 编辑器显示设置: #8, #10, #11, #12)，
  [andreahaku](https://github.com/andreahaku) (采样录制与修剪, #29; SLICE 手动切片与测试, #27, #22)，
  [spinkham](https://github.com/spinkham) (0.9 项目的启动修复, #111; 模拟器的 MIDI 旋钮, #182)，
  [ugai](https://github.com/ugai) (Try 页面的水平旋钮拖拽, #240)，
  [zednaked](https://github.com/zednaked) (ratchets, #100)，
  [jasonpersinger](https://github.com/jasonpersinger) (ROOM 混响点击声修复, #121)，
  [renebohne](https://github.com/renebohne) (MIDI Program Change, #179)，
  [gospodindilly-ops](https://github.com/gospodindilly-ops) (第二核心, #247)，
  [bonszaimusic](https://www.youtube.com/@bonszaimusic) / [fgunited](https://github.com/fgunited)
  (外部 MIDI-clock 序列器与 ARP 相位漂移修复, #269; CC 负载下的 TRS MIDI clock 时间戳记录, #258;
  播放期间的 STEP REC, #256)

扩展频带使用 SLOOP 2.8.5 出厂鼓组定义、电平校准和定点鼓组合成，并适配了来自 [isod89/sloop-fm1](https://github.com/isod89/sloop-fm1/tree/bac9c05ea7627449405aa10e48da21d75b6c8c56) 的 ANALOG、PHASE、LOFI、TRIO、VOICE 和 drawbar 预设，遵循 GPL-3.0-only 协议。鼓组表是由该版本的 gen_drumkits.py 和 drumkit_levels.json 生成的。Jam 提供其自身的音高、音符长度和节奏。
