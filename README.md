# AutoJam FM-1

[简体中文](README.md) · [English](README.en.md)

把 M-VAVE FM-1 变成一支可以跟你接句的小乐队。按 **PLAY** 就有主奏、贝斯、和声和鼓。按 **REC** 弹几个音，再按一次，乐队会记住你的停顿和长短，在接下来的和弦上回答。整套生成与合成都在琴内运行。

**[下载 v1.3.1 固件（FM-1_738）](https://github.com/nasonliu/AutoJam-FM1/releases/tag/v1.3.1) · [中文操作指南](AUTOJAM.zh-CN.md) · [构建与 USB 安装](BUILDING.zh-CN.md)**

## 738 试听

先把轨道页的配器调到 AUTO，调式选风格默认。Blues 的低音在摇摆八分音上爬升，R&B 在小节末用半音接到下一和弦，都节让两组稀疏拨弦轮流回答。

[九种风格对比试听](https://github.com/nasonliu/AutoJam-FM1/releases/download/v1.3.1/FM1-738-AB.m4a) · [曲谱、论文与逐风格听点](docs/STYLE-738.md)

## 上手玩

1. 按 **PLAY**，跟着绿灯数拍。16 个白键从左到右，每四个一组提示小节的四拍。
2. 转 **ALGORITHM** 换风格。海报立即切换，播放中的编配到下一小节生效。14 套海报各有自己的角色、字形和配色。
3. 按 **HOME** 切到 **TRACKS**，转 **SELECT** 选轨、转 **PRESETS** 选音色。底部四格对应面板上的 K1–K4，转动时会放大显示功能和值。停播按 **SAVE** 保存各风格的自选配器。

![从卡带到口琴，14 种风格的琴屏海报](docs/media/FM1-736-themes.png)

FM-1_737 将每种风格的进行扩展到 P1–P6。SELECT 或 ARP 可换进行，普通演奏页 K2 控制四小节段落的变化幅度。[737 编配操作](AUTOJAM.zh-CN.md#fm-1_737-的伴奏变化)

[14 种风格的分章真机录音](https://github.com/nasonliu/AutoJam-FM1/releases/download/v1.3.1/FM1-738-live-14-styles.m4a) · [84 套和弦进行表](docs/FM1-737-progressions.csv)

### 试听存档 · v1.1.0

[播放 19 秒分轨试听](https://cdn.jsdelivr.net/gh/nasonliu/AutoJam-FM1@v1.1.0/docs/media/band-demo.mp3)。每段 2.4 秒。前三段依次是 Pop 鼓组、贝斯、和声；第 4 段合奏。随后依次切换 8-bit、Synthwave、R&B 和 Swing。所有声音均由固件的合成器离线渲染。

### 同一句动机，三种回答（v1.1.0 试听）

试听开头是同一组模拟琴键输入：第一个音稍长，第二个音短，留一点空隙，再按住第三个音。听完三个音，等下一个小节听机器接句。三个示例都只保留主奏，方便比较音色、时值和收尾。

[听 R&B](https://cdn.jsdelivr.net/gh/nasonliu/AutoJam-FM1@v1.1.0/docs/media/reply-7.mp3) · [听 8-bit](https://cdn.jsdelivr.net/gh/nasonliu/AutoJam-FM1@v1.1.0/docs/media/reply-5.mp3) · [听 Synthwave](https://cdn.jsdelivr.net/gh/nasonliu/AutoJam-FM1@v1.1.0/docs/media/reply-6.mp3)

### 演奏与鼓机

FM-1_737 支持 125 个旋律预置和 41 套鼓。转 ALGORITHM 选 14 种编配。Swing 用摇摆时值和叮叮镲，蓝草用短促的反拍和声，8-bit 用芯片音色，Synthwave 用合成低音。轨道页转 SELECT 选轨，再用 PRESETS 修改当前风格的配器，AUTO 恢复该轨默认。HOME 依次切换乐句、舞台、六行轨道和鼓机。舞台键盘手、贝斯手、和声键盘和鼓手的动作由实际起音驱动。

![七个界面与鼓机调音旋钮放大提示](docs/media/FM1-736-panels.png)

鼓机支持 41 套鼓、16 个白键打击音位、四组可保存的 16 步叠加节奏。可以边演奏边敲，也可以按 EDIT 用琴键逐步编鼓。轨道页的四个旋钮分别控制主奏、贝斯、和声和鼓，整机响度用 MASTER。

### 来源与构建

本项目将小吉他 [AutoJam](https://github.com/nasonliu/AutoJam) 的动机引擎移植到 [Felucca](https://github.com/hugelton/Felucca) 的 FM-1 音频与硬件底座上。鼓机的白键打击和演奏反馈交互参考了 [sloop-fm1](https://github.com/isod89/sloop-fm1)。归属及许可证见 [CREDITS](CREDITS.zh-CN.md)、[LICENSING](LICENSING.zh-CN.md) 和 [动机引擎许可证](firmware/autojam/LICENSE)。

递归克隆以取得固定版本的 BSP 和音源。构建依赖见 [BUILDING](BUILDING.zh-CN.md)。按文档配置 SDK 和工具链后运行 `./build.sh`，输出 `build/AutoJam-FM1.fwsc`（设备识别码 FM-1_738）。

在一台 FM-1 上以 110 BPM 录制全部 14 种风格，每种至少 16 小节。共 3,612 步，最大调度延迟 2 ms。音频缓冲超时和 USB 丢包均为 0，累计 31 次声部提前释放。[逐风格真机数据](docs/FM1-738-timing.csv)
