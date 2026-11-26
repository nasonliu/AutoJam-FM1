# AutoJam FM-1

把 M-VAVE FM-1 变成一支可以跟你接句的小乐队。按 **PLAY** 就有主奏、贝斯、和声和鼓。按 **REC** 弹几个音，再按一次，乐队会记住你的停顿和长短，在接下来的和弦上回答。整套生成与合成都在琴内运行。

**[下载 v1.1.0 固件](https://github.com/nasonliu/AutoJam-FM1/releases/tag/v1.1.0) · [中文新手入门与按键图例](AUTOJAM.zh-CN.md)**

### 先听鼓，再听整支乐队

[播放 19 秒分轨试听](https://cdn.jsdelivr.net/gh/nasonliu/AutoJam-FM1@v1.1.0/docs/media/band-demo.mp3)。每段 2.4 秒。前三段依次是 Pop 鼓组、贝斯、和声；第 4 段合奏。随后依次切换 8-bit、Synthwave、R&B 和 Swing。所有声音均由固件的合成器离线渲染。

### 同一句动机，三种回答

试听开头是同一组模拟琴键输入：第一个音稍长，第二个音短，留一点空隙，再按住第三个音。听完三个音，等下一个小节听机器接句。三个示例都只保留主奏，方便比较音色、时值和收尾。

[听 R&B](https://cdn.jsdelivr.net/gh/nasonliu/AutoJam-FM1@v1.1.0/docs/media/reply-7.mp3) · [听 8-bit](https://cdn.jsdelivr.net/gh/nasonliu/AutoJam-FM1@v1.1.0/docs/media/reply-5.mp3) · [听 Synthwave](https://cdn.jsdelivr.net/gh/nasonliu/AutoJam-FM1@v1.1.0/docs/media/reply-6.mp3)

| 录动机 · 橙色 YOU 是手弹输入 | 接句 · 绿色 BAND 是自动主奏 |
|---|---|
| ![按键录入](docs/media/record.png) | ![机器接句](docs/media/reply.png) |

### 演奏与鼓机

转 ALGORITHM 选 14 种编配。Swing 用摇摆时值和叮叮镲，蓝草用短促的反拍和声，8-bit 用芯片音色，Synthwave 用合成低音。PRESETS 可覆盖自动配器。HOME 依次切换乐句、舞台、六行轨道和鼓机。舞台键盘手、贝斯手、和声键盘和鼓手的动作由实际起音驱动。

![FM-1 演奏舞台，来自固件帧缓冲](docs/media/stage.gif)

鼓机支持 9 套鼓、16 个白键打击音位、四组可保存的 16 步叠加节奏。可以边演奏边敲，也可以按 EDIT 用琴键逐步编鼓。轨道页的四个旋钮分别控制主奏、贝斯、和声和鼓，整机响度用 MASTER。

### 来源与构建

本项目将小吉他 [AutoJam](https://github.com/nasonliu/AutoJam) 的动机引擎移植到 [Felucca](https://github.com/hugelton/Felucca) 的 FM-1 音频与硬件底座上。鼓机的白键打击和演奏反馈交互参考了 [sloop-fm1](https://github.com/isod89/sloop-fm1)。归属及许可证见 [CREDITS](CREDITS.md)、[LICENSING](LICENSING.md) 和 [动机引擎许可证](firmware/autojam/LICENSE)。

递归克隆以取得固定版本的 BSP 和音源。构建依赖见 [BUILDING](BUILDING.md)。按文档配置 SDK 和工具链后运行 `./build.sh`，输出 `build/AutoJam-FM1.fwsc`（FM-1_732）。本版通过目标芯片交叉构建和离线分轨渲染，尚待本版真机试听。
