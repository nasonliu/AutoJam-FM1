# AutoJam FM-1

M-VAVE FM-1 独立即兴固件。开机按 PLAY 让乐队起奏，按 REC 后弹琴，再按 REC 把下一句交给机器。若琴键仍按着，等最后一个键松开才结束录入。16 分音符是录入网格，每个音可以有自己的时长。最多录两小节、八个起音。

## 第一次玩，先用 AUTO

1. 把 MASTER 调到舒适音量，按 PLAY。默认是 Pop，先跟着鼓数“一、二、三、四”。
2. 按 REC。屏幕显示 YOU / RECORDING 时，用任意三个琴键弹一句。试试“长、短、停一下、长”，最后一个键可以按到下一小节。
3. 再按 REC，松开最后一个键。等到 BAND / REPLY，听机器怎么接。下排绿条越长，音拖得越久。
4. 保留刚才的动机，转 ALGORITHM 选 Swing、R&B 或 8-bit。播放时在小节线换编配。选 GLO 后把 K3 打开，白键会随当前调式演奏。

![录入](docs/media/record.png) ![回答](docs/media/reply.png)

## 控件

| 控件 | 用法 |
|---|---|
| PLAY / REC | 开始或停止 / 开始或结束动机。停止时按 REC 会同时开播。 |
| MASTER | 整机音量 |
| K1 / K2 / K3 / K4 | 速度、动机音高发展程度、旋律疏密、主奏音量 |
| ALGORITHM / PRESETS | 选 14 种曲风 / 选 AUTO 或浏览七类合成引擎的具名预置 |
| SELECT / ARP | 选 P1 或 P2 / 切换进行 |
| SEQ | AUTO 自动走和弦；LOOP 先选和弦，弹一句后放手让它发展 |
| SEL + 左侧八个白键 | 查看和选择八个和弦，播放中在小节线换和弦 |
| FX + 白键 | 左起依次为大鼓、军鼓、闭镲、开镲、拍手、边击等 16 个打击音位；手敲节奏可参与旋律发展 |
| GLO | 调性页。K1 选主音、K2 选调式、K3 开关白键跟调 |
| OCT− / OCT+ | 键盘降、升八度 |
| HOME / EDIT | 依次看乐句、舞台、轨道、鼓机 / 鼓机中切换打击与步进，其他页返回乐句 |
| ENV / LFO | 步进调整主奏释放时间 / 颤音深度 |
| SAVE | 停止后保存当前动机与演奏设置，重启自动载入。使用项目槽 D；若识别到已有 Felucca 工程会要求再按一次确认。 |

录入时上排 YOU 画输入，自动回答画在下排 BAND。舞台四个角色分别随主奏、贝斯、和声和鼓的起音动作。机器主奏在当前键盘范围内时，对应琴键也会亮。

## 做一小节自己的鼓

按 HOME 到 DRUM PADS，用白键打鼓。K1 选自动鼓组或手选 STD、80、10、66、55、77、DEEP、TIGHT、PERC；K2 选要编辑的打击音；K3 选 A–D 四个节奏；K4 调衰减，按住 ENV 转 K4 调音高。模型鼓会把部分打击音映射到同一件鼓上。

按 EDIT 进入 STEP EDIT。选 KICK 后，按从左数第 1、5、9、13 个白键，得到每拍一下的大鼓；K2 转到 SNARE，按第 5、13 键。再按同一个格可以取消。图案叠在当前曲风的鼓上，播放中切换图案会等到小节线。停播按 SAVE，把四组图案、动机及混音存入槽 D。

## 选风格、选调、手动接和弦

ALGORITHM 可循环选择 Lo-fi、Swing、Ambient、Bluegrass、Bossa Nova、8-bit、Synthwave、R&B、Rock、Pop、中式五声、日式都节、Americana、Blues。GLO 的 K1 可选十二个主音或跟随风格，K2 可选风格默认、自然大/小调、和声小调、大小五声、Dorian、Mixolydian、Lydian、都节或 Blues。比如 K1 选 G、K2 选大调，再用 SELECT 切换 P1/P2，此时和弦和自动旋律一起移调。

按 SEQ 切到 LOOP。按住 SEL 看八个和弦，按对应白键选和弦，弹入动机后留出空间让机器接。HOME 的轨道页依次画大鼓、军鼓类、镲类、贝斯、和声和主奏的起音位置；该页 K1–K4 独立调四轨音量。

## 有线使用与构建

演奏可完全脱离电脑。USB MIDI 通道 16 的 F3–G5 对应面板琴键；CC66 值达到 64 相当于按一次 REC。MIDI Start、Stop 控制播放，节奏由本机 K1 决定。

[下载发布包](https://github.com/nasonliu/AutoJam-FM1/releases/tag/v1.1.0) · [上游构建依赖及 USB 安装说明](BUILDING.md)。使用完整子模块和对应的杰理工具链。默认单核构建，生成文件为 `build/AutoJam-FM1.fwsc`，版本识别码为 `FM-1_732`。Linux x86-64 上设置 JIELI_TOOLCHAIN 和 AC79_SDK 后运行 `./build.sh`。不同初始固件有各自迁移路径，请按原固件的退出说明操作。

硬件底座采用 Felucca 与其 BSP，原许可证和版权声明保留在本目录。旋律引擎移自 AutoJam，见 firmware/autojam 下的 Apache-2.0 许可证和文件头。
