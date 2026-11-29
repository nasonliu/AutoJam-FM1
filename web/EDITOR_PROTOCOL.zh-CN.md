# Felucca 编辑器协议 (SysEx over USB-MIDI)

[简体中文](EDITOR_PROTOCOL.zh-CN.md) · [English](EDITOR_PROTOCOL.md)

固件端位于 `firmware/src/editor.c`。命令 1-15、轨道选择、Dump、步进读取和参数写入 (27, 29, 30, 31) 已在硬件上通过验证。`tests/editor_test.c` 还针对模拟 Flash 进行了真实的 C 处理程序、畸形传输和停止超时测试。用户预设的 Flash 写入和实时推送 (16-26, 32) 具有主机端覆盖测试；但这并不代表其硬件行为已得到验证。步进概率字节 (step chance byte)、运动 (motion) (64) 以及完整备份 (65-67) 仅有主机端覆盖测试 (`tests/editor_test.c`, `tests/backup_test.c`, `web/test_backup.mjs`)。

**v3 (四轨道):** 设备拥有四个轨道，每个轨道为一个合成器声部 (自 1.0 版本起；在此之前，轨道 4 是 GM 鼓组轨道：参见下文 "Track 4 since 1.0")。其中一个轨道被*选中* (设备上的 ALGORITHM，或 `TRACK`)。每一个 v1 / v2 命令都作用于选中的轨道 (其参数、引擎、预设、步进、存储或加载的用户预设)；`TRACK`, `TRACK_MIX`, `TRACK_DUMP` 和 `TRACK_STEP` 可以触达任何轨道。命令编号 1-26 保持不变。

**v4 (任意轨道的参数):** `TRACK_PARAM` 在不改变选中状态的情况下获取或设置任何轨道的参数，并且 `TRACK_CHANGED` 推送会跟随未选中轨道的 Level、Pan 和 Mute 变化。v1-v3 命令在字节层面与之前完全一致；通过 `WATCH` 的第 1 位来请求 v4 功能。

**v5 (鼓组网格):** 一个步进 (step) 还包含 Lane hits 及其重音 (参见下文 "v5: the drum grid")。`STEP_GET` / `STEP_SET` / `TRACK_STEP` 的响应会多出 3 个字节，`STEP_SET` / `TRACK_STEP` 可以选择性地接收这些字节，且 `UP_GET` / `UP_PUT` 在其 Pattern 之后携带用户预设的 16 步网格。之前的每个字节位置保持不变；能够读取响应前几个字节的编辑器仍可正常工作。

**v7 (运动, 概率, 备份, 89 个参数):** 一个步进在其 hits 之后会获得一个概率字节 (chance byte)。`MOTION` (64) 用于读取和编辑轨道录制的旋钮移动。`BACKUP_LIST` / `BACKUP_GET` / `BACKUP_PUT` (65-67) 用于读取和恢复整个设备。P_COUNT 为 89，P_E0 为 81：二十个 FM Operator 参数 (ID 61..80) 被置于引擎参数之前，而引擎参数从 61..68 移动到了 81..88。务必从 `INFO` 中获取 P_E0。`INFO` 以这些功能的带标签能力块 (tagged capability blocks) 结束 (参见 `INFO`)。

**MENU 设置 (1.0.4):** `MENU_DESC` (72) 和 `MENU_SET` (73) 用于读取和设置设备的 MENU 设置，由设备进行描述 (参见末尾的 "MENU settings")；`INFO` 通过 `4E 01 count` 来宣告它们。1.0.5 版本：`MENU_DESC` 的响应在 1.0.4 版本发送的字节之后，以设备上的项目标签 (索引和名称) 结尾。1.3 版本：新增了第 23 项 HOME (DISPLAY) (`4E 01 24`)。

**Ratchet (1.0.5, INFO `52 01 04`):** 一个步进在其 chance 之后会获得一个 ratchet 字节 (其 hits, 1..4)：在步进响应的末尾多出一个字节，并且在步进写入的最后一个字节处是可选的 (参见下文 "Ratchet")。除此之外没有其他变化。

**参数锁定 (1.1, INFO `4C 01 01`):** 一个运动记录（motion record）可以是一个锁定：它的值仅在其所在的步进（step）上发声，并在其后恢复。`MOTION` (64) 获得了操作 5..7（设置锁定、清除步进的锁定、查询类型）；查询和操作 1..4 的响应字节与之前完全一致（参见下文“Parameter locks”）。在工程中，锁定不占用新字节（运动记录 ID 的第 7 位）；对于下文的 DRUM 通道电平，1.1 工程为 FUN9。

**和弦键 (91 个参数, 1.0):** 两个轨道参数 `CHRD` (81) 和 `VOIC` (82) 在引擎参数之前引入，引擎参数从 81..88 移动到了 83..90：P_COUNT 91, P_E0 83。没有任何命令发生变化；从 `INFO` 获取 P_COUNT 和 P_E0 的编辑器可以继续工作（参见下文“The chord keys”）。

**DRUM 通道电平 (99 个参数, 1.1):** 八个轨道参数 `KICK` .. `BELL` (83..90，DRUM 引擎的通道电平) 在引擎参数之前引入，引擎参数从 83..90 移动到了 91..98：P_COUNT 99, P_E0 91。没有任何命令发生变化；工程为 FUN9 (3648 字节，参见“Projects (FUN9)”)。参见下文“The DRUM lane levels”。

**1.2 (FUN10: 104 个参数, 128 个运动记录, NUDGE, song sections; INFO `41 01 00 01`, `54 01 16` 和 `57 01 4`):** 四个轨道参数 `SYNC` `TRIG` `POL` (91..93, LFO 2) 和 `QNTZ` (94, QUANTIZE)，随后是 `SPRD` (95, SPREAD, 在 FUN10 发布之前)，在引擎参数之前引入，引擎参数从 91..98 移动到了 96..103：P_COUNT 104, P_E0 96（在 SPREAD 之前的 1.2 版本：103, 95）。这四个轨道共享 128 个运动记录（之前为 64 个）：`MOTION` 的响应与 1.2 之前一致（最大 64，最多为一个轨道的头 64 个记录），操作 8 会列出所有记录。一个步进在其 ratchet 之后会获得一个 nudge 字节。歌曲的行变成了每个轨道一个插槽（slot）的分段（`SONG` 操作 4..7；操作 0..3 与之前一致）。工程为 FUN10 (3840 字节)。参见下文“1.2: LFO 2, NUDGE, 128 records (FUN10)”和“1.2: song sections”。

**1.4.1 (FM6 的声部库; INFO `56 01 32`):** FM6 的 SLOT (P_E0 + 7) 延伸至 40：9..40 = B1..B32，编辑器会完整地写入一个 32 声部的声部库（命令 74..77）。其他内容均未改变。参见下文“FM6 voice bank (74-77)”。

**1.5 (111 个参数, 保持原样的 FUN10):** 七个轨道参数在引擎参数之前引入，引擎参数从 96..103 移动到了 103..110：P_COUNT 111, P_E0 103。INSERT，`INSRT` `INS A` `INS B` `INS C` `MIX` (96..100，一个带有干/湿比混合的单轨道插入效果，Discussions #78 #177)，随后是 `TYPE` (101, ANALOG 的滤波器 LP / BP / HP, #104) 和 `ESYNC` (102, ENV SYNC: ATK DEC REL 作为基于速度的数值, #175)。没有任何命令发生变化；从 `INFO` 获取 P_COUNT 和 P_E0 的编辑器可以继续工作。工程保持为 FUN10 (3840 字节, 第 66 字节处为 111；剩余 16 字节空间)。参见下文“1.5: the INSERT”和“1.5: filter TYPE, ENV SYNC”。

**1.8 (114 个参数，保持原有的 FUN10 结构):** 在引擎参数之前新增了三个轨道参数，引擎参数从 103..110 移动到了 106..113：P_COUNT 114, P_E0 106。在 EDIT > VOICE 3 的 AFTERTOUCH 中：`AT` (103，按键压力：OFF, 1 .. 10; 仅 F3 .. C5 感应), `ATDST` (104, 作为矩阵的 `DST` 目标) 以及 `ATAMT` (105, -64..63)：即轨道的触后（aftertouch），无论是按键还是 MIDI 的，都作为独立的调制槽进行路由。这三个参数的 0 = 与之前一致。没有命令发生变化；从 `INFO` 获取 P_COUNT 和 P_E0 的编辑器仍可正常工作。工程文件保持 FUN10 格式 (第 66 字节为 114；在 MIDI IN TRACK 的三个参数之前还有 4 字节余量)。

## 消息帧

一个请求的格式为 `F0 7D 46 4C <cmd> <args...> F7`:

- `7D` 是非商业 SysEx ID。
- `46 4C` 是 "FL"。

每个有效的请求都会得到且仅得到一个回复，具有相同的 Header 和相同的 `<cmd>`。
未知命令和无效的固定参数长度不会收到回复；参数错误遵循下文所述的特定命令规则。
固定大小的命令要求精确符合表中的长度；Step Write（步进写入）接受 8 字节的旧版 step、11 字节的 grid step、带有 chance 的 12 字节 step（chance 超过 100 则不回复）或带有 ratchet 的 13 字节 step（ratchet 在 1..4 范围之外则不回复）。每个数据字节均为 7 bit。
MIDI realtime bytes 可能出现在 SysEx 内部；另一个 status 字节会导致部分帧被中止。当编辑器处于监听状态时 (v2, `WATCH`)，设备也会随时发送 push frames (命令 23, 24, 26)。

| 项目 | 编码 |
| --- | --- |
| value (v14) | 2 字节，LSB 在前，存储数值 + 8192，因此范围是 -8192..8191。`[lo, hi]`: value = (lo \| hi << 7) − 8192 |
| u32 (v7) | 5 字节，每个 7 bits，LSB 在前；最后一个字节为 0..15。用于备份命令 |
| string | ASCII 字节，以 0 字节结尾 |
| scope | 0 = 所选轨道的参数 (`P_*`, 0..P_COUNT−1); 1 = 全局参数 (`G_*`, 0..G_COUNT−1) |
| track | 0..3: 轨道 1..4 (synth parts) |
| engine byte | 0..NENGINES−1 (1.0 之前的固件: NENGINES = 其鼓机轨道，无引擎)。编号是固定的，新引擎会追加：0 ANALOG, 1 reserved (1.0 之前的 DIGITAL: 见下文), 2 PHASE, 3 LOFI, 4 SAMPLE, 5 VOICE, 6 TRIO, 7 WHEEL, 8 GRAIN, 9 PHYS, 10 DRUM, 11 NOISE, 12 FM6, 13 SLICE (NENGINES 为 14; 使用 `FELUCCA_SLICE=0` 编译的版本为 13)。设备和编辑器中的排列顺序不同 (ANALOG FM6 PHASE LOFI SAMPLE VOICE TRIO WHEEL GRAIN PHYS NOISE SLICE DRUM: `ENGINE_ORDER`); 但编号保持不变 |

引擎参数为 `P_E0..P_E7`: P_COUNT−8 .. P1_COUNT−1 (自 1.8 起为 106..113; 1.5 .. 1.7 为 103..110; 1.2 .. 1.4 为 96..103; 1.1 为 91..98)，且 `INFO` 会返回 `P_E0`。
它们的含义、范围和名称取决于当前引擎，因此在更改引擎后请重新阅读其 `DESC`。

调制矩阵 (MOD 页面, `firmware/src/mod.c`) 是 ID 为 49..60 的十二个轨道参数 (自 P_COUNT 69 起): 插槽 k (1..4) 的 `SRCk`, `DSTk`, `AMTk` 的 ID 分别为 49 + 3 (k − 1) .. 51 + 3 (k − 1)。

| id | 标签 | 取值 |
| --- | --- | --- |
| 49, 52, 55, 58 | SRC1..SRC4 | 枚举: 0 OFF, 1 LFO, 2 ENV, 3 VEL, 4 KEY, 5 RAND, 6 MODW (CC1), 7 AT (通道声后压力), 8 EXPR (CC11), 9 S&H (保持一个轨道 LFO 周期的随机值), 10 SLEW (从前一周期数值开始滑动的 S&H) |
| 50, 53, 56, 59 | DST1..DST4 | enum (23 names; 21 before 1.5.6): 0 OFF, 1 PITCH, 2 CUT, 3 SHP, 4 AMP (per voice); 5 PAN, 6 DIST, 7 CHO, 8 DLY, 9 REV, 10 RATE (LFO rate), 11 VIB (LFO pitch depth), 12..19 E1..E8 = `P_E0..P_E7`, 20 DEPTH (the track LFO's depth: a gain on LFO DEST and the matrix's LFO source) (per block); 1.5.6 (#213), at the note: 21 VEL (the note-on velocity, AMT 64 = +-127, 1..127), 22 TIME (a sequencer step late, 0..30 ms at AMT 64, at most 7/16 of the step). Firmware before 1.5.6 clamps 21 / 22 to 20 (DEPTH) when it loads them |
| 51, 54, 57, 60 | AMT1..AMT4 | −64..63 (格式 BIPCT) |

`DESC` 将 E1..E8 命名为如下形式；设备会显示该参数对应的引擎标签（即 `DESC` 的 `P_E0 + n`），编辑器也是如此。SRC、DST 或 AMT 为 0 的插槽不起作用；所有默认值均为 0（出厂预设将全部 12 个参数设为 0）。调制不会改变存储的值：`GET`、`DUMP` 和 push 操作报告的是设置后的值。

**DIGITAL (引擎 1) 在 1.0 版本中被 FM6 (基于 Dexed) 取代**。该编号仍被保留：`INFO` 将其命名为 "-"（带有 `FELUCCA_FM4=1` 的构建版本会找回 DIGITAL，并命名为 "DIGITAL"），`NAMES 1` 不列出任何预设，其 EDIT 描述符为带有 DIGITAL 范围的 "-"，且没有任何轨道使用它。任何带来 DIGITAL 声音的操作都会将其作为 FM6 播放，并使用从其数值转换而来的 patch (`firmware/src/fm4_convert.c`; 该 patch 是轨道自身的，`FM6_GET` 会读取它，项目会保留它)：例如 `SET` `G_ENGSEL` = 1 (DIGITAL 的第一个预设)，`PRESET` 1 k (其第 k 个预设)，或者 `UP_LOAD` 一个存储了引擎 1 的插槽 (`UP_PUT` 仍然接收引擎 1：记录保留 DIGITAL 数值，每次加载都会进行转换)，以及带有 DIGITAL 轨道的项目（它们在 E1..E8 上的运动和 id 61..80 的参数会被丢弃）。轨道会报告引擎 12 (FM6) 以及覆盖该声音的 FM6 预设。编辑器对库文件中的 DIGITAL patch 采用相同的转换方式（与固件一致，`test_web.mjs`）。

四个 FM 算子包络（DIGITAL 引擎的 OP1..OP4 ENV 和 OP LEVEL 页面，`eng_digital.c`）是 id 为 61..80 的二十个轨道参数，每个算子五个：算子 k (1..4) 的 `ATK`, `DEC`, `SUS`, `REL`, `LVL` 分布在 id 61 + 5 (k − 1) .. 65 + 5 (k − 1)。由于 DIGITAL 已退役，它们目前是无效的：没有任何页面和编辑器布局显示它们，只有在转换 DIGITAL 声音时才会读取它们（其 FM6 轨道持有默认值）。id 和标签仍然保留（库文件通过标签检索数值）。

| id | 标签 | fmt, range, default |
| --- | --- | --- |
| 61, 66, 71, 76 | ATK | TIME, 0..127, 0 |
| 62, 67, 72, 77 | DEC | TIME, 0..127, 0 |
| 63, 68, 73, 78 | SUS | PCT, 0..127, 127 |
| 64, 69, 74, 79 | REL | TIME, 0..127, 0 |
| 65, 70, 75, 80 | LVL | PCT, 0..127, 127 |

默认值不会改变任何内容：声音与参数存在之前完全相同。主 `ENV`（id 1..4）塑造整个音色；这些参数在此基础上塑造每个算子（operator）。其他引擎会忽略它们，且设备仅显示 DIGITAL 页。所有引擎的描述符都是相同的。

和弦键（设备上的 SCL > CHORD，`firmware/src/chord.c`）是 id 为 81, 82 的两个轨道参数：

| id | 标签 | 取值 |
| --- | --- | --- |
| 81 | CHRD | enum: 0 OFF, 1 DIA3, 2 DIA7 (该键上 ROOT 和 SCALE 的三和弦/七和弦：键中的每个音符), 3 MAJ, 4 MIN, 5 DOM7, 6 MAJ7, 7 MIN7, 8 SUS4, 9 POW (固定形状) |
| 82 | VOIC | enum: 0 CLOSE, 1 OPEN (1-5-3), 2 INV1, 3 INV2, 4 +OCT (根音低八度；七和弦去掉五音) |

当 CHRD 开启时，一个键、该轨道的 MIDI 音符以及琶音器（arp）的持音将演奏和弦（最多 4 个音符），且实时录制会将其写入单个步进；MONO / LEGATO / UNISON 仅演奏其根音；鼓组（DRUM, SLICE）则忽略它。两个默认值均为 0：在设置 CHRD 之前不会发生任何变化。它们属于轨道，就像 ARP 和 SCL 一样：声音加载（出厂预设、`UP_LOAD`、试听）会保留它们，而 motion 永远不会录制它们。

DRUM 通道电平（设备上的 EDIT > LANES / LANES 2，`firmware/src/eng_drum.c`）是 id 为 83..90 的八个轨道参数，每个通道一个：83 KICK, 84 SNARE, 85 CLAP, 86 HATCL, 87 HATOP, 88 TOM, 89 RIM, 90 BELL。百分比 (`F_PCT`)，范围 0..127，默认值 127 = 100 %（即设计时的鼓组），平方律（64 时：约为 −12 dB）。只有 DRUM 引擎会读取它们；编辑器仅在 DRUM 轨道上显示它们（设备的页面）。它们属于声音（而非轨道）：出厂预设会将它们重置为 127，用户预设和工程会存储它们（旧工程加载时为 127），motion 会录制它们。

其他增长的枚举：`P_SDIV` (DIV, id 30) 有 10 个名称 (1/4, 1/8, 1/16, 1/32, 8T, 16T, 1/2, 1/1, 2BAR, 4BAR; 前六个保持其数字), `P_AMODE` (id 17) 有 15 个 (OFF, UP, DN, UPDN, RND, ORD, REPEAT, 以及自 1.2 版本起新增的 DNUP, UP+8, CONV, DIVG, PINKY, THUMB, WALK, CHORD: 数值 7..14, 追加; 只识别 7 个名称的编辑器会通过 `DESC` 的名称显示数值) 以及全局的 `G_CLOCK` (id 2, label "CLK") 有 3 个 (INT, USB, TRS)。`G_MIDI` (id 12) 是一个没有任何读取项的 USB / TRS 枚举。自 1.5.1 版本起，延迟的 `G_DTIME` (全局 id 4, label "TIME") 有 13 个名称：P_SDIV 的十个名称保持相同数值，然后是 1/8D, 1/16D, 1/4D (数值 10..12, 点音符: 为四分音符的 3/4, 3/8, 3/2); `DESC` 会发送全部 13 个，最大为 12。P_SDIV, P_ARATE 和 LFO 的 SYNC 保持其列表不变。设备的旋钮按长度步进 TIME，从最长开始 (4BAR 2BAR 1/1 1/2 1/4D 1/4 1/8D 1/8 1/16D 8T 1/16 16T 1/32); 按名称长度排序的编辑器会将 "n/mD" 识别为 1.5 x n/m。只识别十个名称的编辑器会通过 `DESC` 的名称显示 10..12；将 10..12 `SET` 到一个 1.5 版本的设备上会被截断至 9 (4BAR)。自 1.5.6 版本 (#218) 起，`P_QUANT` (id 27, label "QNT") 有 5 个名称: OFF SNAP WHITE SEQ, 然后是 SEQ+T (数值 4, 追加: SEQ, 且序列的音符在吸附前会经过 TRN 移位，就像按键一样)。只识别四个名称的编辑器会通过 `DESC` 的名称显示 4；旧版固件会将存储或 `SET` 的 4 截断至 3 (SEQ: 序列会吸附，但不会移位)。FX 层的 REV THROW 和 ECHO THROW (1.5.1) 仅用于性能表现：没有参数，协议中也不存在。

**已弃用的枚举值 (别名)。** 不再存在的数值会保留其编号，因此存储的声音依然有效: `DESC` 会像它当前播放的数值一样对其命名 (一个别名)，设备本身不会持有它 (对其进行 `SET` 操作会落在该数值上，且回复也会说明这一点)，且其旋钮会跳过它。对于重复的名称，当该名称对应原始值时，原始值是第一个值，否则它是最后一个与之关联的值；编辑器应当仅列出原始值，并在遇到别名时通过其名称进行显示。当前情况：SAMPLE SET 和 GRAIN SRC 1 以及 4 (曾为 TRANH, PERC) = 0 PIANO; DRUM KIT (engine 10, E1) 1, 2, 3 (曾为 HAND, CYM, H+CYM; 1.0.5) = 6 (66), 5 (10), 8 (77): 其名称为 STD 66 10 77 80 10 66 55 77 (1.5.6, #216: 随后追加了 9 DEEP, 10 TIGHT, 11 PERC; 旧版固件会将它们截断至 8, 77), 设备的旋钮步进为 STD 80 10 66 55 77 DEEP TIGHT PERC。1.0.5 之前的编辑器 (名称的第一个 = 原始值) 在 1..3 提供 66 10 77 并隐藏 6 5 8: 它设置的值仍然播放正确的鼓组，且设备会以 6 5 8 进行回复。

## 命令

| cmd | 请求参数 | 回复参数 |
| --- | --- | --- |
| 1 INFO | — | version string, NENGINES, P_COUNT, G_COUNT, NSTEP, P_E0, then NENGINES engine-name strings, then (v3) NTRK (4), then (v6) CHAIN_ROWS (16), then the tagged blocks `55 01 uiCaps`, `4D 01 64 01`, `42 01 3`, `46 01 nfactory nbank`, `53 01 3`, (1.0.3) `50 01 3` and (1.0.4) `4E 01 count` (MENU settings; 12, 1.1: 15, 1.2: 17, 1.1.5: 18, 1.2: 23, 1.3: 24, 1.5: 25, 1.5.5: 32) and (1.0.5) `52 01 4` (ratchet) and (1.1) `4C 01 1` (parameter locks) and (1.2) `41 01 00 01` (128 motion records: two 7-bit bytes, LSB first; `4D 01 64 01` keeps saying 64) and `54 01 16` (a step's nudge, 1/16 of a step) and `57 01 4` (song sections: a slot per track, SONG ops 4..7) and (1.4.1) `56 01 32` (FM6's voice bank: cmds 74..77, SLOT 9..40) and (1.5) `43 01 16` (MIDI LEARN's map: cmds 78, 79) and (1.5.5) `4B 01 NCOND` (a step's condition) and (1.6) `45 01 5` (CUSTOM palette: cmds 80, 81) (below); older firmware ends earlier |
| 2 GET | scope, id | scope, id, v14 |
| 3 SET | scope, id, v14 | scope, id, v14 (the value after clamping). Setting global `G_ENGSEL` (id from DESC label "ENG") changes the engine: its defaults, then its first preset (as on the device) |
| 4 DUMP | — | engine, preset, then P_COUNT × v14 (the selected track), then G_COUNT × v14 (globals) |
| 5 DESC | scope, id | scope, id, fmt, min v14, max v14, def v14, label string, unit string, then for an enum (fmt 8) one name string per value (at most 24; firmware before the matrix: at most 16) |
| 6 STEP_GET | index 0..NSTEP−1 | index, n (0..4 notes), note0..note3, time (0 NOTE, 1 TIE, 2 REST), flags (1 accent, 2 slide), vel, then (v5) hits (3 bytes, below), then (v7) chance 0..100, then (`52 01`) ratchet 1..4, then (`54 01`, 1.2) nudge + 8 (0..15: −8..+7 sixteenths of the step), then (`4B 01`, 1.5.5) condition 0..11 (0 none; with one the chance byte says 100) |
| 7 STEP_SET | index, n, note0..3, time, flags, vel [, hits (3 bytes, v5) [, chance 0..100 (v7) [, ratchet 1..4 [, nudge + 8, 0..15 (1.2) [, condition 0..11 (1.5.5)]]]]] | same as STEP_GET (after the write). Without the hits the step keeps its own; without the chance, the ratchet or the nudge it keeps its own. The chance can only follow the hits, the ratchet the chance, the nudge the ratchet, the condition the nudge; a nudge byte above 15 or a condition above 11: no reply, nothing written. Without the condition byte a chance of 100 keeps the step's condition (below) |
| 8 PRESET | engine, preset | engine, preset (applies the preset's sound to the selected track and sends; the steps and the track's own parameters stay, see "Sound loads and undo"). For another track, select it with `TRACK` first |
| 9 PROJECT | op (0 load, 1 save, 2 query), slot 0..3 | op, slot, used (1/0). Save writes flash: allow ~2 s; it stops the transport first (see "Saves while playing") |
| 10 NAMES | engine | engine, count, count preset-name strings, then the two edit-page titles |
| 11 SMP_BEGIN | slot 0..2 | slot, rc (0 ok). Erases the slot's header sector: the slot is empty from now on |
| 12 SMP_WRITE | slot, offset (3 × 7 bit, LSB first), pack7 data (≤ 256 bytes) | slot, offset, rc: 0 ok, 1 arguments, 2 erase, 3 write, 4 slot in use (send SMP_BEGIN first). Offset ≥ 512 and a multiple of 256; writes go in increasing order (a write at a 4 KiB boundary erases that sector) |
| 13 SMP_END | slot, pack7 header (480 bytes) | slot, rc: 0 ok, 1 size, 2 header, 3 data CRC, 4 flash, 5 zones |
| 14 SMP_ERASE | slot | slot, rc (erases the whole slot, ~1 s) |
| 15 SMP_INFO | — | slots, slot KiB, then per slot: zone count (0 = empty), name string, data KiB |
| 16 UP_LIST | start, count (1..16) | start, count, total slots, then per slot: used (0/1), engine, name string ("" if unused); 1.2: then one category byte per slot listed (below; 0 if unused) |
| 17 UP_GET | slot | slot, used, engine, name, P_COUNT × v14, 16 × (note, flags), then (v5) kind (0 a note pattern, 1 a drum grid) and for kind 1 16 × hi; 1.2: then the category |
| 18 UP_PUT | slot, engine, name, P_COUNT × v14, 16 × (note, flags) [, kind 0 or 1, 16 × hi (v5) [, category (1.2)]] | slot, rc (0 ok, 1 args, 2 flash). Writes flash: allow 1 s |
| 19 UP_STORE | slot, name | slot, rc. Stores the current sound: engine, parameters, the first 16 sequencer steps as the pattern (TIE steps → flag 4) |
| 20 UP_LOAD | slot | slot, rc (0 ok, 1 empty/invalid). Applies its sound (not its pattern; the steps stay) |
| 21 UP_ERASE | slot | slot, rc |
| 22 WATCH | on (0/1; v4: 3 = also `TRACK_CHANGED`) | on (0/1; v4 firmware: 3 when 3 was asked for). While on, the device pushes cmds 23, 24, 26 (and 32 with bit 1) |
| 23 CHANGED (push) | — | scope, id, v14 |
| 24 RELOAD (push) | — | engine, preset, then (v3) the selected track |
| 25 PING | — | 0 |
| 26 STEP_CHANGED (push) | — | index, then (v3) the selected track |

| cmd (v3) | 请求参数 | 回复参数 |
| --- | --- | --- |
| 27 TRACK | — (query), or track (select it) | selected track, NTRK, then per track: engine byte, preset, level v14, mute (0/1), armed (0/1, live recording) |
| 28 TRACK_MIX | track (get), or track, level v14 (0..127), mute (set) | track, level v14, mute: the track's `P_LEVEL` and `P_MUTE` |
| 29 TRACK_DUMP | track | track, engine byte, preset, P_COUNT × v14 (that track's parameters; no globals) |
| 30 TRACK_STEP | track, index (get), or track, index, n, note0..3, time, flags, vel [, hits (v5) [, chance (v7) [, ratchet [, nudge + 8 (1.2) [, condition (1.5.5)]]]]] (set) | track, index, n, note0..3, time, flags, vel, then (v5) hits, then (v7) chance, then (`52 01`) ratchet, then (`54 01`) nudge + 8, then (`4B 01`) condition |

| cmd (v4) | 请求参数 | 回复参数 |
| --- | --- | --- |
| 31 TRACK_PARAM | track, id (get), or track, id, v14 (set); id = `P_*` (0..P_COUNT−1) | track, id, v14 (the value after clamping, as `SET`). The selection does not change; no push about the editor's own write |
| 32 TRACK_CHANGED (push) | — | track, id, v14: `P_LEVEL`, `P_PAN` or `P_MUTE` of a track that is not selected changed on the device (only while `WATCH` was sent with bit 1) |

| cmd (v7) | 请求参数 | 回复参数 |
| --- | --- | --- |
| 64 MOTION | track (query); track, 1, on 0/1 (play on / off); track, 2 (clear); track, 3, step, id, v14 (set an event); track, 4, step, id (delete an event or a lock); (1.1) track, 5, step, id, v14 (set a lock); track, 6, step (clear the step's locks; step 127: every step's); track, 7 (query with the kinds); (1.2) track, 8 (every record, with the kinds) | track, rc, on (0/1), count (this track's events and locks), max (64), then count × (step, id, v14); after ops 5..7 (1.1) then count × kind (0 automation, 1 lock), in the same order. 1.2: ops 1..7 list at most the track's first 64 records (count ≤ 64, max 64: as before); op 8 answers track, rc, on, count lo, count hi, max lo, max hi (two 7-bit bytes each, LSB first; max 128), count × (step, id, v14), count × kind |
| 65 BACKUP_LIST | — | 1, rc, count (11), then per object: id, size u32, crc u32 |
| 66 BACKUP_GET | id, offset u32, count lo, count hi (≤ 256) | id, rc, offset u32, count lo, count hi, pack7 data |
| 67 BACKUP_PUT | op 0 begin: 0, id, size u32, crc u32; op 1 data: 1, id, offset u32, pack7 data; op 2 commit: 2, id; op 3 abort: 3, id | op, id, rc |

在没有 Flash 的情况下（启动时未发现 Flash 部分），`SMP_BEGIN`、`SMP_WRITE`、`SMP_END` 和 `SMP_ERASE` 不会有回复。

**pack7:** 每组最多 7 个字节，每个字节前都有一个字节保存它们的高位 (bit j = byte j 的 bit 7)。掩码必须至少包含一个后续数据字节；最后一组中未使用的掩码位必须为零。过大或不完整的传输将被拒绝；`SMP_WRITE` 最多解码 256 字节，`SMP_END` 正好为 480 字节。

**User sample slot** (每个 80 KiB，SAMPLE 引擎设置 USR1..USR3；参考上传工具 `tools/fm1_sample_upload.py`，槽位构建器 `sampleio.user_slot`；其编辑器的移植版本由 `web/test_web.mjs` 进行逐字节校验): 头部位于 0，ADPCM 数据位于 512。

| 偏移 | 字段 |
| --- | --- |
| 0 | magic `"FSMP"` (u32 0x504D5346), u16 version 1, u8 zone count 1..16, u8 0 |
| 8 | name, 8 ASCII 字节 (0 填充) |
| 16 | u32 data length (bytes), u32 CRC-32 (zlib) of the data, 8 bytes 0 |
| 32 | 16 zones × 28 bytes: u32 off (在数据中), n (samples), loop start, loop end, rate (Hz / 44100 × 65536); i16 root × 16 (MIDI note), ADPCM predictor at the loop start; u8 step index at the loop start, lo note, hi note, looped (0/1) |

数据为 IMA ADPCM，4 bit，低半字节在前，从 predictor 0 和 step index 0 开始。
全部采用小端序 (little endian)。

该插槽的最后 4 KiB 扇区（偏移量 0x13000）保存了在设备上手动设置的 SLICE 切片（`src/slice_store.c`：魔数 `"SLM1"`、样本长度和数据 CRC、切片起始位置），当数据离开该插槽时处于空闲状态（最多 77,312 字节）。上传操作会像处理其他数据一样覆盖此处；不属于该插槽样本的记录将被忽略。

`fmt` 值 (`firmware/src/core.h`)：

| 数值 | 名称 | 数值 | 名称 | 数值 | 名称 |
| --- | --- | --- | --- | --- | --- |
| 0 | INT | 5 | CUTOFF | 10 | NOTE |
| 1 | PCT | 6 | DB | 11 | ONOFF |
| 2 | BIPCT | 7 | SEMI | 12 | OCT |
| 3 | TIME | 8 | ENUM | 13 | STEPS |
| 4 | LFOHZ | 9 | BPM | | |

编辑器应显示带有单位的值；不需要与其在设备上的格式完全一致。

## v2: 用户预设 (user presets)

一个用户预设 = 引擎 (0..NENGINES−1)，名称 (1..12 个字符，ASCII 32..126；设备会以大写形式显示)，所有 P_COUNT 乐器参数 (每个 v14，顺序与 `DUMP` 一致)，以及一个 16 步模式：
16 × (音符 0..127 (0 = 休止)，标志位: 1 accent, 2 slide, 4 tie, 8 | 16 the ratchet − 1 (带有 `52 01` 的固件；在此之前，0: x1，且此类固件在加载模式时会丢弃这些位))。加载一个预设会像加载工厂预设一样应用该声音的引擎和参数（轨道自身的参数、steps 和 LEN 保持不变；参见 "Sound loads and undo")。存储的模式会被保留并通过 `UP_GET` 返回；在设备上执行 SAVE > PHRASES 时，它会将其列为 "U07" 并加载，同时包含存储的 LEN (最多 16)、DIV、SWING 和 GATE。插槽编号为 0..31 (设备显示为 U01..U32)。

- `UP_LIST`：计数在 16 和最后一个槽位处截断（若 start ≥ 32：count 为 0，无条目）。
- 空槽位的 `UP_GET` 的结构与已使用的槽位相同，即 used 为 0, engine 为 0, name 为 "" 且所有数值均为 0。
  数值会在其范围内按当前的参数顺序返回。
- `UP_PUT`：若槽位 ≥ 32、engine ≥ NENGINES、name 为空、长度超过 12 或包含不在 32..126 范围内的字节，或者 frame 不完整或过大，则 rc 返回 1。数值会被钳制（clamped）到该 engine 对应的范围内。带有 flag 4 的 note 会作为 tie（note 0）存储；rest 的 flags 会被丢弃。
- **DRUM** (engine 10) 在 1.0 版本之前是 PHYS 的 MODEL 4 (DRUM)。若一个包含 E1 (MODEL) = 4 的 PHYS 记录（当时存储或通过旧版编辑器通过 `UP_PUT` 发送）被读取，则会被识别为 DRUM engine：设备会对其进行重写（engine 为 10；E1..E8 {MODEL, TUNE, TONE, DECY, SNAP, ACC, KICK 0..127, PERC 0..127} 变为 {KIT = PERC / 32, TUNE, TONE, DECY, SNAP, ACC, KICK 0 PUNCH / 1 ROUND (旧版 ≥ 64), DRV 0}），且 `UP_GET` / `UP_LIST` 会以此形式返回。工程（Projects）也会执行相同的操作。现在的 PHYS 的 MODEL 为 0..3 (MODAL STRNG MEMB SYMP)。
- **SAMPLE SET 4** 在 1.0.2 版本之前是 PERC，即 General MIDI drum kit。若一个 E1 (SET) = 4 的 SAMPLE (engine 4) 记录（当时存储或通过 `UP_PUT` 发送）被读取，则会被识别为带有其默认 kit 的 DRUM engine：设备会对其进行重写（engine 为 10, E1..E8 = DRUM KIT 的 {0, 64, 70, 64, 64, 100, 0, 0}，其他数值和 pattern 保持原样）。工程以及 `PRESET` 4 / 4 也会执行相同的操作（工程的 track 会保留其 steps）。SET 4 本身保持不变（`DESC` 将其命名为 "PIANO"：这是一个别名，类似于 SET 1；`SET` 为 4 时会落到 0），且 USR1..USR3 保持为 5..7；GRAIN 的 SRC 4 会播放 PIANO。
- **DRUM KIT 1..3** 在 1.0.4 版本之前分别是 HAND, CYM 和 H+CYM（STD 带有 conga / claves，一个 cymbal，或两者都有）。自 1.0.5 版本起，它们播放 VA kits 66, 10 和 77，且持有其中一个的记录会加载为该 kit：`UP_GET` / `UP_LOAD` 会返回 KIT 6, 5 或 8（记录本身不会被重写）。工程、motion events 和 `SET` 也会执行相同的操作。
- `UP_STORE`：name 为 "" 时，使用设备自动生成的名称进行存储（engine name + slot number，例如 "ANALOG 07"）。若槽位或名称错误，则 rc 返回 1。
- rc 2 = flash 写入失败或不存在 flash。flash 写入失败会使 RAM 和 flash 中保留之前的记录，包括其名称。在没有 flash 的情况下，有效的更改仅存在于 RAM 中，直到断电（`UP_PUT` / `UP_STORE` / `UP_ERASE` 会首先停止传输，参见“Saves while playing”；如果设备无法在 100 ms 内停止，则返回 rc 2 且不进行写入）。
- Frames 保持在 640 字节以下（`UP_PUT` 为 5 + 1 + 1 + 13 + 2 × P_COUNT + 32 + 1，加上 category 后为 18 字节）。
- **Categories (1.2, Discussion #90)。** 用户预设（user preset）有一个声音分类：0 none, 1 BASS, 2 LEAD, 3 PAD, 4 PLUCK, 5 KEYS, 6 DRUM, 7 FX, 8 OTHER（仅限追加；设备的 PRESETS > LIST 会根据此项进行过滤，其 NAME 屏幕用于设置此项）。`UP_LIST` 在所有槽位条目之后，为每个列出的槽位发送一个字节（空槽位为 0）；`UP_GET` 以此结尾（在 kind 0 之后，或在 kind 1 的 16 字节之后）。若保存的记录没有分类（在 1.2 版本之前，或由不发送分类的编辑器发送），则会报告其 engine 的分类：DRUM 和 SLICE 为 6 DRUM，否则为 8 OTHER。`UP_PUT` 将其视为 kind 及其 16 字节之后的单个字节（发送 kind 0 和 16 个零作为 note pattern）；0 表示不存储，9 或更多则返回 rc 1。旧版编辑器会读取到它已知的部分并忽略其余部分；1.2 版本之前的固件会拒绝带有 category 的 `UP_PUT`（返回 rc 1），因此请仅向能够通过 `UP_GET` 返回该分类的设备发送此项。设备将其保存在记录中一个不被任何数值使用的字节里（记录的布局保持不变；旧版固件也会保留它）。出厂预设（factory presets）的分类是设备内置的（`src/category.c`），不会被发送。

**在设备上：** SAVE > USER 页面：KNOB 1 选择插槽，KNOB 2 用于 LOAD，KNOB 3 用于 ERASE，KNOB 4 用于 SAVE；
OCT+ 执行所选操作，OCT- 返回。在已使用的插槽上执行 SAVE 会询问
"OVERWRITE U07?" 并通过 OCT+ / OCT- 进行确认。SAVE 使用自动命名。PRESETS 旋钮和 SAVE > PRESETS 浏览器会越过出厂预设，继续进入已使用的用户预设。

**Flash** (`firmware/src/upreset.c`)：两个存储对象（`OBJ_UPRESET0/1`，位于 0xDC000..0xDFFFF 的 A/B 扇区对），共 16 条记录，每条记录 192 字节，位于 bank 头部之后（魔数 "UPB1"、记录大小、插槽数量；若不匹配则读取为为空的 bank）。每条记录保留其布局版本（读取版本 1..5；其他版本：为空）以及存储时的 P_COUNT；另一个计数通过 count 进行映射（最后 8 个值为 P_E0..P_E7，前面的值按顺序为 P_LEVEL..，缺失的值为默认值）。版本 4（音符模式）和版本 5（鼓点网格）将每个值存储为一个字节，即 value + 64，因此 P_COUNT 可达 127；版本 1..3 存储的是 16 位值。
线缆格式保持不变：`UP_GET` / `UP_PUT` 仍携带 v14 值，且对于超出 −64..127 范围的值，`UP_PUT` 现在返回 rc 1。在 SLICER 参数（SLCR, PAT, RATE, DEPTH：ID 为 45..48）于 P_E0 之前加入之前，P_COUNT 为 53 (P_E0 45)；之后变为 P_COUNT 57, P_E0 49；随后十二个矩阵参数（ID 为 49..60）加入：P_COUNT 69, P_E0 61。编辑器从 `INFO` 中获取两者；使用 53 存储的记录加载时 SLICER 为关闭状态且所有矩阵插槽均关闭，使用 57 存储的记录加载时所有插槽均关闭。此后，二十个 FM 算子参数（ID 为 61..80）在 P_E0 之前加入：P_COUNT 89, P_E0 81。使用 69 存储的记录加载时其参数处于默认值，这不会改变任何内容。接着是和弦键（ID 为 81, 82）：P_COUNT 91, P_E0 83；使用 89 (或 69) 存储的记录加载时 CHRD 为 OFF 且 VOIC 为 CLOSE，其引擎值在 83..90。然后是 DRUM 通道电平（ID 为 83..90）：P_COUNT 99, P_E0 91；使用 91 (1.0.x) 或更低版本存储的记录加载时，每个通道均为 127 (100 %)，其引擎值在 91..98。

## v5: 鼓点网格

DRUM 轨道（引擎 10）在设备上编辑为一个 8 通道 × 步进的网格 (SEQ > STEP)。该网格存在于步进本身中，因此每个引擎都拥有它：

- **Hits.** 每个 step 都有一个 lane mask `hit` 和一个 accent mask `acc`（位 l = lane l，`acc` 仅作用于命中的 lanes）。各 lanes 与 General MIDI note 分别演奏：0 KICK 36, 1 SNARE 38, 2 CLAP 39, 3 HAT CL 42, 4 HAT OP 46, 5 TOM 45, 6 RIM 37, 7 BELL 56（一个 VA kit 在每个 lane 上演奏其自身的部分：KIT 66 在 lane 5 上演奏 conga，在 lane 6 上演奏 77 claves，在 lane 7 上演奏 77 cymbal）。在任何引擎上，一个 NOTE step 会先演奏其 notes，然后演奏其 hits（DRUM 击打其 lanes，synth 演奏其 pitches）；力度为 127 的 hit 为 accented，其余则为该 step 的力度（0 = 96）。TIE 或 REST step 不演奏任何 hits。
- **On the wire**（在 `vel` 之后）：`hit & 127`, `acc & 127`, 然后是 `(hit >> 7) | (acc >> 7) << 1`。由 8 个 step bytes 组成的 `STEP_SET` / `TRACK_STEP`（v5 之前的编辑器）会保持 step 的 hits 不变；发送 `0, 0, 0` 可将其清除。
- **Notes on lanes.** 一个 step 的 notes 仍按原样演奏；设备在每个 note 击中的 lane 上显示该 note（GM 35..81，其余被折叠到其对应的 36..47 八度音阶中：TOM 上的 low tom 41，BELL 上的 crash 49）。当设备编辑一个 step 的某个 lane 时，该 lane 上的 notes 会变成该 lane 的 hit。加载到设备 DRUM track 中的 Patterns（SAVE > PHRASES，例如 12 BEAT），以及在 grid 出现之前保存的项目中的 DRUM tracks，其 lanes 的 notes 将作为 hits（演奏相同的 notes 和 velocities）。
- **Sound loads 永远不会转换 steps**（与之前相同）：将一个 track 切换为 DRUM 或从 DRUM 切换出来都会保留其 notes 和 hits。
- **User presets.** 从前 16 个 steps 击中某个 lane 的 DRUM track 中存储的用户 preset，持有的是一个 16-step grid 而不是 note pattern（record version 3；version 5 带有 byte values）。`UP_GET` 在 16 个 (note, flags) 对（hits, accents）中给出其低 7 位，然后是 kind 1 和包含 bit 7 的 16 字节（bit 0 为 hits，bit 1 为 accents）；note pattern 以 kind 0 结束。使用 kind 1 和这 16 字节的 `UP_PUT` 会存储一个 grid（accents 仅作用于 hits）；如果不带 extension，则 note pattern 与之前相同。如果发送了 extension，它必须恰好为 17 字节：kind 0 或 1 后跟 16 字节（kind 0 会忽略这些字节）。未知的 kind、截断的 extension 以及多余的字节会被拒绝且不改变 slot（1.2：其后的一个字节是 category，见下文）。
  v5 之前的 Firmware 会将 grid record 显示为空。
- **Projects** 在 v5 中使用格式 5 ("FUN5")：每个 track 包含 10-byte steps 和 40 个 reserved bytes。FUN6 保留了这些字段并增加了 song chain（见下文 v6）；FUN7 是当前的格式（见下文 v7）。旧格式会在加载时进行转换。

## v2: 实时同步

- `WATCH 1` 开始推送。在任何类型的最后一次请求（大约每 1 s 发送一次 `PING`）之后 3 s、USB 重置以及主机断开连接时，监听会自动结束；`WATCH 0` 会立即结束监听。
- **CHANGED** (scope, id, v14)：设备上的参数发生了变化（旋钮、菜单、`P_*` 的序列器编辑），而非由编辑器自身的 `SET` 命令引起。合并处理：每个 (scope, id) 最多每 20 ms 发送一次，并携带最新值。
- **RELOAD** (engine, preset)：加载了引擎、预设、用户预设或工程；重新读取引擎参数的 `DESC`、`DUMP` 以及步骤。在编辑器通过 `PROJECT` 加载和 `UP_LOAD` 请求加载内容后，也会发送此消息。在编辑器自身的 `PRESET` 和对 G_ENGSEL 的 `SET` 操作之后，不会发送此消息（适用于 INFO 为 `53 01` 且 bit 1 为 1 的固件）：由于编辑器会在回复后重新读取 `DUMP`，因此设备会将加载视为已知状态（引擎、预设以及加载所改变的参数）；此时任何尚未处理的设备变更（在设备上选择了加载、其他轨道或旋转了旋钮）仍会像以前一样被推送。旧版固件在这些操作后也会发送 `RELOAD`；跳过自身回显的编辑器应仅在 bit 1 为 0 时这样做。
- **WATCH while watching** (固件 INFO 为 `53 01`, bit 0 为 1)：在相同的 USB 连接上已经处于监听状态时执行 `WATCH 1`（或 3），会保留尚未推送的内容，因此刚刚发生的变更仍会被推送。旧版固件会将所有内容重新视为已知（在重新执行 `WATCH` 后重新读取 `DUMP`）。`WATCH 0`、3 s 超时和 USB 重置将结束监听；下一次 `WATCH` 将从当前值开始。
- **STEP_CHANGED** (index)：设备上的序列器步骤发生了变化（录制、清除、步骤编辑、模式加载）；而非在编辑器自身的 `STEP_SET` 之后。
- 推送帧具有标准的报头。可以在任何时间接受它们，包括在等待回复时：通过 cmd 匹配回复（23, 24 和 26 永远不会是回复）。设备每 ~5 ms 最多发送几个，且仅在 USB 发送队列有空间时发送，因此推送永远不会延迟回复。

## v3: 轨道

- **自 1.0 版本起的 Track 4** 与 tracks 1..3 一样是一个合成器部件：`DUMP` / `RELOAD` / `TRACK` / `TRACK_DUMP`
  提供其真实的引擎字节（上电时：DRUM，预设 DRUM KIT，即 General MIDI 映射），且 `PRESET`、`SET` 操作作用于
  `G_ENGSEL`、`UP_LOAD` 和 `UP_STORE`；其电平即为其 `P_LEVEL`。命令的字节格式与之前保持一致；仅含义发生了变化。1.0 版本之前的固件在此处有一个 GM 鼓轨：引擎字节为
  NENGINES，没有预设（`UP_LOAD` / `UP_STORE` 返回码 1），其电平为全局的 `G_DRLVL`。现在的鼓是任何部件上的
  DRUM 引擎：第一个 C 键是底鼓 (C2 = 36)，音符即 GM 编号。
- 全局变量 `G_DRCH`、`G_DRLVL`、`G_DRREV`（ID 24..26：旧鼓轨的 MIDI 通道、电平与
  混响发送）保留其 ID，且 `G_COUNT` 保持为 27。`G_DRLVL` 和 `G_DRREV` 是无效的：`DESC` 显示
  标签 "-"，范围 0..0，且没有任何页面显示它们。ID 24（`G_DRCH`，自 1.0 起不再读取）在 1.0 版本后为 `G_RTYPE`：
  混响的模型，`DESC` 标签为 "TYPE"，枚举值为 ROOM (0) / SPRING (1) / HALL (2, 自 1.2 起)，位于
  REVERB 页面 (FX)。上电值（`DESC` 默认值）自 1.2 起为 HALL，此前为 ROOM；工程会保留其自身的值，而
  FUN7 之前的格式工程将其加载为 ROOM。MIDI 通道 10 不再具有特殊含义（通道 1..4 播放 tracks 1..4，通道 5..16 自 1.0.3 起被忽略；在启用 ROUT SEL 时，每个通道都对应所选的 track）。
- 使用 `TRACK` 选择一个轨道不会触发 `RELOAD`（编辑器会重新读取 `DUMP`、step 以及引擎本身的 `DESC`）；而在设备上选择轨道则会触发（使用新轨道的 `RELOAD`）。
- 触发（Pushes）仅针对所选轨道：`CHANGED` (作用域 0) 和 `STEP_CHANGED` 指向该轨道，而对其他轨道的更改（例如从 MIDI 实时录制到另一个轨道、`TRACK_*` 写入）不会触发任何内容。
- 电平与静音也是所选轨道的 `P_LEVEL` / `P_MUTE` (`SET`)；`TRACK_MIX` 可以触达其他轨道。预设和用户预设会改变部件的声音，但会保持其 `P_LEVEL`、`P_PAN`、`P_MUTE`。
- 工程 (`PROJECT`) 会保存并加载所有四个轨道、当前选择、歌曲链 (song chain) 以及运动 (motion)（FUN7；FUN5 增加了鼓网格 drum grid，FUN6 增加了链 chain）。格式 6..1 会被转换；格式 1 的工程会加载到 track 1。
  1.0 版本之前保存的工程会将其鼓轨作为 track 4 加载，并使用 DRUM 的音色包（在 1.0.2 之前为 SAMPLE PERC），且保留其 step。
- 旧版固件（`INFO` 中没有 NTRK）：只有一个乐器；跳过轨道 UI。

## v4: 任何轨道的参数

- **查询方法：** 发送 `WATCH 3`。v4 固件返回 3；v3 (0.8) 固件返回 1，且不知道命令 31 / 32（无回复），并且永远不会推送 `TRACK_CHANGED`。`WATCH 1` 的行为与 v2 / v3 完全一致（返回 1，无 `TRACK_CHANGED`）。通过 bit 0 来匹配 `WATCH` 的回复。
- `TRACK_PARAM` 的限幅作用类似于 `SET` scope 0：将其限制在该参数的范围内；将引擎参数 `P_E0..P_E7` 限制在该轨道引擎的范围内。具有固定范围（min = max）的参数会保持其原值。若轨道 ID ≥ NTRK 或 id ≥ P_COUNT，则不返回任何回复。对于已选中的轨道，其作用与 `SET` scope 0 相同。
- `TRACK_CHANGED` 永远不涉及当前选中的轨道（其变更仍属于 `CHANGED` scope 0）。其合并方式类似于 `CHANGED`（每个轨道和 id 最多每 20 ms 发送一次，发送最新值），并且在编辑器自身执行 `TRACK_PARAM` / `TRACK_MIX` 写入操作时不会发送。在选择变更（`RELOAD` 或编辑器的 `TRACK` 操作）后，设备会将当前值视为已知状态。

## 编辑器实现说明

- **每次仅处理一个请求。** 在发送下一个请求之前，请等待约 10–50 ms 的回复，每个请求都来自同一个队列，且包含 keep-alive `PING`。设备会保留一个传入的 SysEx 帧，直到主循环对其做出响应；在此之前到达的帧将被整个丢弃（不予回复）。帧永远不会被部分接收：USB 会交付每一个数据包（已确认、重试），而丢弃的帧不会留下任何痕ils。在全速状态下，任何大小直至最大请求的帧都是安全的（一个 256 字节的 `BACKUP_PUT` / `SMP_WRITE` 分片：线路上为 306 字节，缓冲区为 640 字节）；不需要进行字节间的节拍控制。如果存在第二个正在进行的请求（流水线操作，或来自另一个线程的 keep-alive），第二个请求将会丢失：没有回复，且随后的 `BACKUP_PUT` / `SMP_WRITE` 分片将被拒绝（rc 1，偏移量）。在 FM-1 上使用 USB 1.0 进行测试：逐个发送 256 字节的分片，下一个分片在回复回调中发送，560 个中的 560 个均被接收（每个约 10 ms）；如果下一个分片在回复之前发送，则每第二个分片都会被丢弃。
- **跟随设备。** 使用 v2 固件时，使用 `WATCH` 和 `PING`（见上文）。旧版固件不会主动推送任何内容（对 `PING` 无回复）：当页面可见时，大约每 300–500 ms 轮询一次 `DUMP`。
- **端口。** 设备的 MIDI 端口名为 "Felucca" (USB 1209:0001)。更新使用相同的端口与其他 SysEx（即 `F0 22 24 35 …` 键，`00 59 …` 帧）；切勿从编辑器发送这些内容。自 1.0 版本起，同一个 USB 设备还具有音频输入（"Felucca"，44.1 kHz 立体声；bcdDevice 3.11；自 1.1 版本起为 44.1 或 48 kHz，由主机决定，bcdDevice 3.21（若 MENU > USB SERIAL OFF 则为 3.20））；MIDI 端口和此协议保持不变，且两者在计算机录音时均可工作。
- **全局 ID。** `G_ROUTE`（id 14，标签 "ROUT"；在设备上为 MENU > MIDI > MIDI IN，自 1.2 版本起；在 1.1.5 及更早版本中为 GLO > SYSTEM ROUT）曾是一个占位符（"--"，范围 0..0）；自 1.0 版本起，它是 MIDI IN 路由：0 "CH1-4"（通道 1..4 → 轨道 1..4；即以前项目存储的内容。在 1.0.2 之前，每隔一个通道会播放选定的轨道；自 1.0.3 起，通道 5..16 被忽略：包括音符、弯音、CC、触后、panic 和 reset），1 "SEL"（每个通道 → 选定的轨道）；自 1.2 版本起（仅限追加）：2 "CH5-8"，3 "CH9-12"，4 "CH13-16"：通道 5..8，9..12 或 13..16 → 轨道 1..4，其余通道像 CH1-4 一样被忽略，且该组键的 MIDI 输出位于该组对应的轨道通道上。id 14 的 `DESC` 给出了范围 0..4 和五个名称；在加载此类项目时，1.2 之前的固件会将 2..4 限制为 1 (SEL)。1.5.5 (#202，仅限追加)：5 "TRACK"，每个轨道位于其独立的通道上，由 MENU 设置 26..29 指定（T1..T4 CHANNEL：1..16，OMNI = 任何没有轨道的通道，OFF = 无；默认为 1..4，因此使用默认设置的 TRACK 为 CH1-4）。两个轨道共用的通道将播放第一个轨道；没有任何轨道的通道将被视为超出范围而忽略。音符、弯音、CC（CC map, CC1, panic CCs）、触后和程序变更 (Program Change) 均随之进行；MIDI LEARN 的 CC 仍会设置它们各自的轨道（来自

（音轨所能接收的任何通道）；按键的 MIDI out 对应于该音轨的通道（OMNI / OFF：其 CH1-4 通道）。`DESC` 提供 0..5 的范围。这些通道位于 FUN10 的空闲字节中，属于项目的一部分（如下文所示："MIDI IN TRACK in a project"）；包含 TRACK 的项目将 id 14 存储为其通道所构成的块（按顺序为通道 5..8：CH5-8 ..），否则为 CH1-4，因此 1.5.1 及更早版本（从未读取过这些字节）会使用该块打开它。
这两个设置均不影响此 SysEx 协议或 MIDI clock。id、`G_COUNT` (27) 和项目格式保持不变；它随项目一起保存和加载，与其他全局参数一致。编辑器在 GLOBAL > MIDI 下显示它。1.2 版本：GLO > GLOBAL 和 GLO > SYSTEM 页面已移除；BPM、SWG 和 CLK（id 0..2）属于 HOME > CLOCK，TUNE (id 3) 和 ROUT (id 14) 在 MENU 中进行编辑（AUDIO > TUNE, MIDI > MIDI IN；以及下文中的 MENU 设置 2搭建 22 和 21）。它们的 id、范围、名称和存储方式（项目）均未改变。`G_MIDI`、`G_SYNC`、`G_INFO` (12, 13, 15) 不再出现在任何页面上（MIDI 的值从未被读取：SYSTEM 页面的卡片显示 USB 状态；SYNC 是占位符；CPU 是实时读数）：设备的 MENU > SYSTEM > INFO 显示 USB 状态和 CPU 负载；它们的 `DESC` 保持不变。
- **声音加载与撤销。** 更改音轨声音的加载操作（`PRESET`、`G_ENGSEL` 的 `SET`、`UP_LOAD`，以及设备上的相同操作）仅更改声音本身：即引擎和声音的参数。它绝不会更改 steps，也不会更改音轨自身的参数：`P_LEVEL`、`P_PAN`、`P_MUTE` (0, 39, 40)、ARP 页面、SCL 和 LEN / DIV / SWING / GATE (17..32) 以及 SLICER (45..48)。它会丢弃音轨已录制的 motion（设备上长按 SAVE 可以将其恢复）。（在 1.0 版本之前，preset 还会设置 arp 并用其 pattern 替换 steps；出厂 preset 会关闭 SLICER。）每个命令的字节布局均未改变。Patterns 在设备上加载 (SAVE > PHRASES) 或由编辑器通过 `STEP_SET` / `TRACK_STEP` 写入。
    设备保留一份上一次加载前（针对任意音轨）的音轨副本；在设备上长按 SAVE 0.7 秒可交换回被加载操作所更改的内容（声音；在执行 SAVE > PHRASES 加载后，则是 steps 和 LEN / DIV / SWING / GATE）。在同一个音轨上连续进行且中间没有更改内容的加载操作，将保留第一次加载前的副本；在选中音轨加载后的 1.5 秒内执行 `SET` (scope 0) 被视为该加载操作的一部分，因此试听（通过 `G_ENGSEL` 然后通过 `SET` 设置 patch 的值，由于 `UP_LOAD` 会跳过音轨自身的参数，故这些参数也被跳过）与下一次加载操作仍会撤销到第一次加载前的状态。`PROJECT` 加载不进行副本备份。
- **播放时保存。** Flash 擦除会导致音频静音并使 sequencer 停顿片刻。在 transport 播放时，设备会拒绝执行自身的保存操作（"STOP TO SAVE"）；编辑器的 `PROJECT` 保存、`UP_PUT`、`UP_STORE`、`UP_ERASE`、`BACKUP_LIST`、`BACKUP_PUT` 以及 sample 的 BEGIN / WRITE / END / ERASE 都会停止 transport。

首先（`BACKUP_GET` 不会：它在传输运行时返回 rc 3）。如果未在 100 ms 内停止，则不启动闪存操作：用户预设命令
返回 rc 2，采样命令返回非零 rc，备份命令返回 rc 3。PROJECT 保留其现有的响应结构
(op, slot, used)；失败的 PROJECT 保存不会得到回复，从而允许编辑器报告
超时，而不是确认之前的 used slot。之前的 slot 会被保留。
待处理的 PLAY 或 SONG 开始也会阻止设备保存。
- **已发布的采样。** 重复具有相同已提交标头的 SMP_END 会成功，而无需另一次写入或区域扫描。在 SMP_BEGIN 之前，不同的标头会被拒绝 (rc 2)，因此正在发声的采样音色无法看到其 zone table 的更改。
- **安全性。** `PROJECT` 保存、采样插槽命令、`UP_PUT` / `UP_STORE` / `UP_ERASE` 以及下文标记的偏好设置写入会执行闪存写入，且仅在 Felucca 自身的存储器中进行；绝不会写入 app 或更新区域。

## v6: 歌曲链

INFO 在 NTRK 之后追加 CHAIN_ROWS (16)。早期的 INFO 字节和命令编号保持原位。没有尾随字节意味着没有 SONG 命令：隐藏其控制控件。

| cmd | 请求参数 | 回复参数 |
| --- | --- | --- |
| 33 SONG | op 0 query; op 1 set, count 0..16, count × (slot 0..3, repeat 1..16); op 2 start; op 3 stop | op, rc, count, running 0/1, row 0..15, remaining repeats, count × (slot, repeat) |

一个 set 必须恰好拥有 `2 + count × 2` 个参数字节。rc 0 = 已接受，
1 = 无效行（或开始时链为空），2 = 忙碌，3..6 = 源 slot 0..3
为空。被拒绝的 set 会保留之前的所有行。Set 编辑 RAM；PROJECT 保存会使其持久化，PROJECT 加载会将其召回。stop/start 在下一个音频块之前得到确认；query 报告实际的运行状态。`row` 和 `remaining` 仅在运行时有意义。行始终从 0 开始，以 track 1 的 loop 作为 repeat 和 transition 的边界；最后一行停止。

一行（a row）会获取其保存的 project slot 中的全部四个 tracks 的 steps（及其 chance）以及 LEN / DIV / SWING / GATE，并保留当前的音色、混音、ARP、音阶和效果。自 1.2 版本起，一行是一个每个 track 拥有一个 slot 的 section（参见 "1.2: song sections"）：ops 0..3 仍然有效，它们的行是该 slot 上包含其四个 tracks 的 section。在开始之前会复制四个源，播放过程中不进行闪存操作。
停止时会恢复原始的可编辑 pattern 和时值。源共享 project slots；覆盖一个 slot 会在下次开始时改变其用途。

STEP_GET / TRACK_STEP 和 WATCH 报告正在播放的源。在链式播放期间，STEP_SET / TRACK_STEP 写入，SET / TRACK_PARAM 写入 LEN / DIV / SWING / GATE，且 MOTION 编辑 (rc 3) 会被忽略并返回当前值。其他声音和混音参数仍保持可编辑。录音和面板 pattern 编辑也需要 STOP。旧版编辑器可以继续工作；旧版固件不会收到来自新编辑器的 SONG 请求。

项目现在会写入 FUN7（如下所示），即在相同的 A/B 分区中写入相同的 3388 字节。FUN6 的大小相同；
FUN5（3352 字节）和 FUN1–FUN4 在转换时链条为空，且不会改变采样槽（sample-slot）布局。
链行（chain row）还会播放其源项目的运动（motion）（当轨道的引擎不是保存的那个时，会跳过 FM 算子参数的事件）。

## v7: 触发概率、旋钮自动化与 MIDI 时钟

- **Chance.** 每个 Step 都有一个概率，范围为 0..100 %，作为该 Step 回复的最后一个字节（以及可选的 Step 写入的最后一个字节）。100 是默认值，也是所有旧 Pattern 所持有的值；0 表示该 Step 永不播放。每当一个 Step 轮到时，设备会进行一次掷骰，涵盖其所有内容：音符、鼓点打击声以及 TIE。掷骰失败则不播放任何内容，并释放之前正在响亮的声音。Chance 会保存在 Project (FUN7) 和 Song Row 中；用户预设 (User Preset) 不存储它。在设备上更改此值会推送 `STEP_CHANGED`。
- **Motion** 是每个 Step 记录的旋钮移动：由四个 Track 共享的 64 个事件。一个事件为 (track, step 0..63, parameter id, value)。当一个 Track 播放其 Motion 时，该 Step 会设置该值并在下一个 Step 改变它之前保持该值；循环会从声音自身的数值重新开始，停止播放则会将声音自身的数值还原。可以被记录的参数 (`motion_param`)：ID 为 0..16 (LEVEL, ENV, LFO)，33..36 (DIST, CHO, DLY, REV)，38 (GLIDE)，39 (PAN)，44 (DETUNE)，61..80 (FM 算子参数) 以及 83..90 (DRUM Lane 的电平)，91..98 (Engine 参数；不包括和弦键 81, 82)。当 Track 处于 Armed、Playing 且 Selected 状态时，设备会记录来自其旋钮以及 `SET` / `TRACK_PARAM` 的参数变化。
  - 单独针对 Track 的 `MOTION` 是查询指令。`on` 0 会保留数据并停止播放；1 则开始播放。Clear 会删除该 Track 的事件并将其关闭；在设备上，可以通过按住 SAVE 来撤销此操作。
  - Set: `value` 必须在对应 Track Engine 的参数范围内（且需在 −64..127 之间）；当 64 个事件已满时，新事件会收到 rc 2（设备显示 "MOTION FULL"），已存在的事件则会被更新。一次 Set 操作会开启该 Track 的 Motion。删除一个不存在的事件会执行成功。
  - rc: 0 表示 ok，1 表示无效 (step ≥ 64，无法记录的 id，或超出范围的 value)，2 表示已满，3 表示当前有 Song 正在播放。若 Track ≥ NTRK，`on` 大于 1 或任何其他长度，则不会收到回复。
  - 事件按存储顺序返回。设备不会主动推送 Motion 变化：请轮询 `MOTION`（Web 编辑器会主动推送，而 Sequencer 标签页则是显示当前状态）。
  - `DUMP`、`TRACK_DUMP`、用户预设存储和 Project 保存会给出声音自身的（基础）数值；`GET`、`SET` 以及推送指令则给出当前正在响亮的值，这在 Motion 事件生效期间会有所不同。
  - 设备上的 Pattern Load 和 Pattern Clear 会丢弃 Track 的 Motion；设备的 UNDO 可以将其恢复。`MOTION` clear 通过相同的 undo 副本执行同样的操作。自 1.1.5 版本起，声音加载（预设、`PRESET`、`G_ENGSEL`、`UP_LOAD`、`INIT SOUND`）会保留 Motion，因为 Engine 保持不变；当 Engine 发生变化时，属于该 Engine 自身 ID 的记录（E1..E8 的 `P_E0..P_E7`，DIGITAL 的 61..80，DRUM Lane 的电平）会被丢弃，而其余两类参数均会保留，PLAY 状态也保持不变（在 1.1 版本之前，声音加载会丢弃整个 Motion）。加载后请轮询 `MOTION`。

- 设备自身的参数锁定编辑（按住一个 step + 一个旋钮，SEQ > AUTOMATION (1.1.5 的 AUTO LIST)）会通过其 UNDO 进行；`MOTION` 操作 3..7 则不会（1.1.5 中的协议保持不变）。
- **Projects (FUN7)。** 3388 字节，小端序，与之前的 A/B 分区相同：`46 55 4E 37` ("FUN7")，大小 u32 (3388)，27 个全局参数为 i16 (第 8..61 字节)，sel, parts, phys (62..64)，以存储形式保存的 P_COUNT (第 66 字节)，然后从第 68 字节开始，针对 4 个轨道中的每一个：P_COUNT 字节 (数值 + 64)，engine, preset，每步 9 字节，共 64 steps (4 个 note；n | time << 3 | flags << 5; vel; hit; acc; chance 字节，其中 0 = 100 %, 1..100, 101 = never；带有 `52 01` 的固件：ratchet − 1 位于 vel (bit 0) 和 chance 字节 (bit 1) 的第 7 位，参见 "Ratchet")；接着是 song chain，然后是 motion (260 字节：count, on mask, 2 reserved, 64 × (track << 6 | step, id, i16 value); 1.1: id 字节的第 7 位标记了一个 parameter lock，参见 "Parameter locks")；预留尾部在第 3371 字节前均为零；第 3372..3383 字节是项目的名称 (自 1.0 起：ASCII 32..126, 大写, 0 填充; 全零 = 无名称，如之前的固件所写入；不在 32..126 范围内的字节会被读取为无名称，它绝不会拒绝该项目)；最后 4 字节是之前所有内容（包括名称）的 FNV-1a 哈希值。设备会自行命名项目 (SAVE > PROJECT, NAME)；编辑器的 PROJECT 保存会保留当前名称，且备份文件将此名称作为 3388 字节的一部分进行携带。FUN6..FUN1 加载时没有名称，且其范围受限于今日的范围。小于 P_COUNT 的计数会被映射为用户预设的处理方式，motion 事件的 id 也是如此：一个拥有 89 个参数的 FUN7，其 engine 参数的事件位于 81..88，加载后变为 83..90 (其 P_E0 下方的 id 保持不变)。68 + 4 × (91 + 2 + 576) + chain + motion = 3040 字节：剩余 332 字节。
- **Projects (FUN8, 包含 FM6)。** FUN7 的布局方式相同，`46 55 4E 38` ("FUN8")，大小 3584：第 3040 字节之前的数据与上述相同（剩余 16 字节），四个轨道的 FM6 patch 作为打包的 128 字节记录 (参见 "FM6 patches") 位于第 3056..3567 字节，名称位于 3568..3579，哈希值最后。FUN7 (3388) 及更早的版本加载时，每个轨道都使用初始 patch。备份、`PROJECT` 和编辑器的项目文件均携带这 3584 字节。
- **Projects (FUN9, 自 1.1 起)。** FUN8 的布局方式相同，`46 55 4E 39` ("FUN9")，大小 3648：P_COUNT 为 99 导致数据变为 68 + 4 × (99 + 2 + 576) + chain + motion = 3072 字节，这不再能放入 FUN8 的 patch 之前。FM6 patches 位于 3120..3631 (其前方剩余 48 字节)，名称位于 3632..3643，哈希值最后。FUN8 (3584, 91 个参数) 通过计数进行映射加载 (lane levels 为 127，engine 数值及其 motion 事件和 locks 从 83..90 变为 91..98，lock 的第 7 位保持不变)；FUN7 及更早的版本与之前相同。固件 1.0.x 会拒绝 FUN9 (因其大小、magic 和 P_COUNT)。备份、`PROJECT` 和编辑器的项目文件均携带这 3648 字节；一次备份 `PUT` 操作会占用 3648, 3584 或 3388 字节。

- **Projects (FUN10, 自 1.2 版本起)。** FUN9 的布局相同，`46 55 4E 41` ("FUNA"，本文档中指 FUN10)，大小为 3840（一个完整的存储对象）：位于第 66 字节的 P_COUNT 为 104，且每条轨道占用 104 字节（在 SPREAD 功能之前的版本中为 103 字节；按计数加载）；每个 step 的 nudge（−8..+7，4 位补码）位于其四个 note 字节的第 7 位（note j 的 nudge 位于第 j 位；所有旧格式均将其写入为 0）；motion block 为 388 字节：count、on mask、2 个保留位、128 × (track << 6 | step, id (bit 7 为 lock), value 为有符号字节 −64..127)；歌曲的 chain 是其 sections（84 字节，参见 "1.2: song sections")。68 + 4 × (104 + 2 + 576) + chain + motion = 3268；FM6 patches 位于 3312..3823（其前方有 44 字节的剩余空间），名称位于 3824..3835，最后是 hash。FUN9 (3648, 99 个参数, 64 条 4 字节记录) 通过计数映射加载 (LFO 2 关闭, QUANTIZE 开启, SPREAD 为 0, 引擎值及其 motion 从 91..98 移动到 96..103)，每个 nudge 为 0；FUN8 及更早版本与之前相同。1.2 版本之前的固件会拒绝 FUN10（因其大小和 magic 标识），因此编辑器不得向其发送此类文件（`BACKUP_PUT` 开始时，由于其大小原因，响应 rc 为 1）。备份、`PROJECT` 以及编辑器的项目文件都携带这 3 840 字节。
- **MIDI clock** 没有 SysEx。`G_CLOCK` 用于选择源：0 INT, 1 USB, 2 TRS。使用 1 或 2 时，sequencer 会根据该端口的 Clock 脉冲进行 step 推进（忽略另一个端口），Start (0xFA) 从 step 0 重新开始，Continue (0xFB) 继续运行，Stop (0xFC) 停止；BPM 遵循输入的 tempo (40..240)，若 500 ms 内没有脉冲则停止 transport。更改 `G_CLOCK` 会导致其停止。
- Pitch bend, sustain (CC64), RPN 0 (bend range, ±0..24 semitones), CC120 / 121 / 123 仅限 MIDI，没有参数、协议或保存的状态。标准的 CC map (1.1: CC5 7 10 71..75 91 93 94, README "MIDI in") 像旋钮一样设置参数：编辑器将这些更改视为 `CHANGED` / `TRACK_CHANGED` 推送。

## 细分连击

INFO 在 MENU 设置标签 (`4E 01 count`) 之后宣传 `52 01 4`：一个 step 最多可以播放 4 次。没有该标签的固件没有 ratchet 字节（将每个 step 读取为 1）。

- NOTE step 的 ratchet 2..4 会按设定的次数（其 notes 和 drum hits）等量地重复该 step 的 swing 部分，每个部分都会重新触发并保持该部分的 GATE。chance 在该 step 中仅进行一次 roll（roll 失败：无任何 part）。slide 进入时会滑入第一个 part；它永远不会 slide 或 tie 到下一个 step。1（默认值，所有旧 pattern 均如此）表示该 step 与之前一致。TIE 和 REST step 会忽略此参数。
- `STEP_GET` / `STEP_SET` / `TRACK_STEP`: chance 之后的字节，范围为 1..4。flags 字节保持 1 个 accent，2 个 slide（双向）；如果不带 ratchet 字节进行写入（使用旧版编辑器），则会保留该 step 的 ratchet。
- 在设备上：通过 SEQ > AUTOMATION (1.2; 最多至 1.1.5 SEQ > CHANCE, KNOB 3) 中的 RATCH 行，以及 KNOB 4 x1..x4 进行设置；piano roll 和 DRUM grid 会在其 parts 中绘制出带有 ratchet 的 step。更改此参数会触发 `STEP_CHANGED`。
- 保存在 projects 中（FUN7 / FUN8 布局保持不变：velocity 字节的 bit 7 是 ratchet − 1 的 bit 0，chance 字节的 bit 7 是其 bit 1；在所有旧项目中均为 0，加载时为 x1），同时也保存在 backups 和 song rows 中。不支持 ratchet 的旧版 Firmware 会拒绝加载包含该参数的项目。用户 preset 的 note pattern 会在其 flags (8 | 16) 中保留它；而 drum grid record 没有空间存储它，因此加载时为 x1。

## 参数锁定

INFO 在 ratchet tag (`52 01 4`) 之后宣传 `4C 01 1`。不含此参数的 Firmware 则没有 locks。

- **lock**（锁定）是一种运动记录（与四条轨道共享相同的 64 个记录，每条轨道各占一个，包含 step 和 id，两种类型均可），其值仅在其所在的 step 上发声。当该 step 播放时（其 chance 已通过；不播放的 step 不应用其任何 lock）；该值在 step 开始时、音符之前被设置，并持续整个 step（包括其 ratchet 部分）；下一个 step 会恢复没有 lock 时所发出的值：即在该次遍历中，该 id 在该 step 之前的最新 automation event 的值，否则为声音自身的值。**automation event**（设备在 REC 开启时记录的内容）在其所在的 step 设置其值并保持，与之前一致。可以被锁定的 ids 是 motion 可以记录的那些（`motion_param`，见上文）；AUTOMATION 的 PLAY OFF 也会绕过 locks，其 CLEAR 会清除它们。
- `MOTION` 5 设置一个 lock (track, 5, step, id, v14)：作为 op 3，其值为该轨道引擎参数范围内的值，当使用 64 个记录时 rc 为 2。在同一个 step 和 id 上的 lock 和 automation event 是同一个记录：op 3 作用于 lock 会将其变为 automation event，op 5 作用于 automation event 会将其变为 lock。Op 4 可以删除其中任何一种。Op 6 (track, 6, step) 移除该 step 的 locks（step 127：移除所有 step 的 locks），其 automation events 保持不变。Op 7 (track, 7) 是查询操作。Ops 5..7 的响应方式为：先响应查询，然后按相同顺序（0 为 automation，1 为 lock）每个记录返回一个类型字节；查询和 ops 1..4 的响应方式与 1.1 版本之前一致，其中 lock 会被读取为 automation event。
- 在工程中（FUN9；motion block 的布局与 FUN7 / FUN8 相同），lock 是其 id 字节的第 7 位被设置为 1 的 motion 记录（ids 低于 128：P_COUNT 为 99）。所有 1.1 版本之前的工程均不包含 lock；FUN8 / FUN7 的 1.1 开发版构建可能会持有一些，且在加载时，它们的 ids 会移动到当前的位置（对于 FUN8，从 83..90 移动到 91..98），同时保持第 7 位。1.1 版本之前的固件会拒绝包含 lock（id 超出其范围）的工程，因为它们使用的是较新的格式；备份和 song rows 也是如此。
- 在设备上：在 SEQ > STEP 模式下，按住一个 step 并转动 KNOB 1..4。这些旋钮会锁定最后显示的 sound page 的四个参数（HOME 的四个，ENV, LFO, FX, EDIT 1 / 2, ..；当按住 step 时，卡片会显示它们）。在 DRUM 网格上，step 即其白键（同时按住多个：每个都会获得 lock；在敲击时按下某个键，只有在未转动旋钮的情况下松开才会移除该 lock）；在 piano roll 上，则是正在输入的 step（其 note keys 被按住的状态）。[EDIT] 在按住 step 时点击可清除其 locks；单独使用 EDIT 则会清除该 step 及其 locks。roll 和 grid 会标记持有 lock 的 steps；AUTOMATION 会显示计数 (LOCK)。

## 1.2: LFO 2, NUDGE, 128 records (FUN10)

INFO 在 locks 标签 (`4C 01 1`) 之后，宣传了 `41 01 00 01`（motion 容量，128 表示为两个 7-bit 字节，LSB 优先）和 `54 01 16`（一个 step 的 nudge，单位为 1/16 step）。不包含这些内容的固件：64 个记录，没有 nudge 字节，P_COUNT 为 99。

- **Parameters**（始终来自 `INFO` / `DESC`）：91 `SYNC`（枚举 OFF 4BAR 2BAR 1/1 1/2 1/4 1/8 8T 1/16 16T 1/32，默认 OFF：每个音符值对应一个基于 tempo 的 LFO 周期，使用内部或外部时钟），92 `TRIG`（NOTE FREE，默认 NOTE：在新的 phrase 开始时于 PHS 重启，或者永不），93 `POL` (BI UNI，默认 BI：−1..+1，或 0..+1 且深度相同地向单侧延伸），94 `QNTZ` (OFF ON，默认 ON：每个 step 在其起始点；OFF 则播放 nudge)。默认设置与之前的 1.2 版本一致。`SYNC` `TRIG` `POL` 属于声音属性（由 sound load 设置；用户预设存储它们）；`QNTZ` 属于轨道属性（类似于 LEN DIV SWING GATE：sound load 保留它；编辑器的试听不得发送它，与其他的 track-own ids 一致）。这四个参数都不能作为 motion 录制（`MOTION` 3 / 5 回复 rc 1），且没有任何 MIDI CC 可以设置它们。95 `SPRD` (0..127, PCT, 默认 0: 每个 voice 在 PAN 上，如前所述)：POLY / UNISON 轨道的 voices 会根据 SPRD / 2 在 PAN 的左右两侧交替（127：极左 / 极右）；MONO 和 LEGATO 会忽略此参数。它是声音属性（出厂预设设置为 0，用户预设存储它），并且可以作为 motion 录制。引擎参数为 96..103。ANALOG 的 `WAVE` (E0) 增加了 5 SYNC（OSC 2 与 OSC 1 硬同步，DTN 为其间隔，SHP 路由对其进行扫频）和 6 SUB（OSC 2 为低八度的方波，MIX 为其电平）；`DESC` 保留 DTN / MIX 的标签（设备会对其重新标记）。
- **Nudge:** 在 `STEP_GET` / `STEP_SET` / `TRACK_STEP` 中 ratchet 之后的字节（设备上的更改会推送 `STEP_CHANGED`），nudge + 8 (0..15: −8 = 早半个 step .. +7 = 晚 7/16, 8 = 在 step 上)。不带此值的写入将保持原有的 step。设备会实时记录它，并将其设置在 SEQ > AUTOMATION 的 NUDGE 行中（以及 STEP，即按住的 steps + PRESETS）；它在轨道的 `QNTZ` 为 OFF 时起作用（在设备上：AUTOMATION 的 QUANTIZE 行；不适用于 ratchet step：其组成部分会分割该 step）。
- **Motion:** 128 个记录由四个轨道共享，包含两种类型。操作 1..7 的回复与之前的 1.2 版本一致（`max` 为 64，存储顺序中最多为轨道的头 64 个记录：当轨道不再持有更多记录时，之前的编辑器仍可继续工作）；操作 8 (track, 8) 使用两个 7-bit 字节的 count 和 max 以及类型来响应每个记录。当使用这 128 个记录时，设置情况为：rc 2。
- **Projects** 是 FUN10（见上文）；用户预设存储 104 个参数（1.5 版本为 111；UP_GET / UP_PUT：P_COUNT 值，如 INFO 所述）。

## 1.5.5: 条件触发

INFO 在 MIDI LEARN 的标签 (`43 01 ..`) 之后宣传 `4B 01 0B`（一个 step 的条件，共 11 个）。不含此功能的固件：没有 condition 字节（回复以 nudge 结束）。

- **字节：** 在 `STEP_GET` / `STEP_SET` / `TRACK_STEP` 的 nudge 之后（设备上的更改会推送 `STEP_CHANGED`）：0 无，随后是 1 `1:2`, 2 `2:2`, 3 `1:3`, 4 `2:3`, 5 `3:3`, 6 `1:4`, 7 `2:4`, 8 `3:4`, 9 `4:4`, 10 `FILL`, 11 `!FILL` (NOT FILL)。一个 step 具有概率或条件，但两者不同时存在（由一个字节存储）：若带有条件，则回复的概率字节为 100（条件以 100% 运行）。`a:b` 表示在每经过 b 个 track 循环时，在其 loop a 上运行该 step（遍历其 LEN，从 PLAY 开始计算，且从每个 SONG section 开始计算），`FILL` 表示在设备按下 FILL 时（GLO + E4）运行，`!FILL` 表示在未按下时运行。
- **写入：** 使用条件字节 (1..11) 时，step 会获得该条件（概率字节被忽略）；0 则清除条件并应用概率字节。如果不使用条件字节（旧版编辑器），100 的概率会保留 step 的条件，因为该编辑器读取到 1 处为 100 并将其写回；任何其他概率都会替换它。因此，旧版编辑器永远不会丢失其未显示的条件，除非用户手动设置了该 step 的概率。
- **工程 (Projects)：** FUN10 的大小保持不变。概率字节（`0` = 100 %, 1..100, 101 = 从不）占用 102..112 用于条件（`102 + c - 1`）；113..127 会拒绝该工程。**固件 1.5 / 1.5.1 会拒绝带有条件的工程**（其检查范围要求为 0..101）：此时该插槽读取为空，其数据在被新数据覆盖前保持不变。完整的备份也会以同样的方式携带它。
- **编辑器 (Editors)：** 使用条件代替概率显示（设备的 DETAIL 和 AUTOMATION 会显示 `COND 1:4` 而非 `CHANCE 50%`），并在 INFO 包含 `4B 01` 后发送条件字节。

## 1.5: INSERT

在引擎参数之前的五个 track 参数，位于 1.5 的 TYPE 和 ESYNC 之前（见下文；与它们一起，P_COUNT 为 111，P_E0 为 103；始终从 `INFO` 中获取两者）：

| id | 标签 | 取值 |
| --- | --- | --- |
| 96 | INSRT | enum (仅限追加): 0 OFF, 1 SOFT, 2 HARD, 3 FOLD, 4 FUZZ, 5 CRUSH, 6 PHASR, 7 FLANG, 8 CHOR; 默认 OFF |
| 97 | INS A | 0..127, 默认 64: SOFT .. FUZZ DRIVE (PCT), CRUSH BITS (1 + v / 8: 1..16), PHASR / FLANG / CHOR RATE (LFOHZ) |
| 98 | INS B | 0..127, 默认 96: SOFT .. FUZZ TONE (CUTOFF), CRUSH RATE (v / 8 选择 689 919 1.1k 1.4k 1.8k 2.2k 2.8k 3.7k 4.4k 5.5k 7.4k 8.8k 11k 15k 22k 44k Hz), 扫频参数为 DEPTH (PCT) |
| 99 | INS C | 0..127, 默认 96: SOFT .. FUZZ LEVEL (DB, 如 LVL: 112 = 0 dB), CRUSH LPF (CUTOFF), 扫频参数为 FDBK (PCT) |
| 100 | MIX | 0..127 (PCT), 默认 127: dry / wet; 0 = 完全为 dry track，逐位对应 |

`DESC` 提供上述通用标签和格式（`INS A` .. `INS C`, PCT）：97..99 的含义取决于引擎上的 96，即引擎参数；一个按 TYPE 显示它们的编辑器使用该表（设备也是如此：`params.c ins_desc`）。所有五个参数都属于声音（出厂预设设置 OFF 和默认值，用户预设存储它们，试听会发送它们），并且可以作为 Motion 和 Locks 进行录制（`MOTION` 3 / 5: rc 0）。当 TYPE 为 OFF（或 MIX 为 0）时，音轨的播放方式与 1.5 版本之前完全一致。旧版本通过计数加载：FUN10 的参数为 104 个 (1.2 .. 1.4) 或 103 个，FUN9 及更早版本，用户预设为 104 个或更少：INSERT OFF，其引擎值和 Motion 会向上移动到 103..110。1.5 之前的固件会将具有 111 个参数的 FUN10 显示为 EMPTY，并在备份 `PUT` 时拒绝它（其 P_COUNT 大于自身）；如果 Flash 中已存在 111 个参数的用户预设记录，则通过计数进行映射（INSERT 被丢弃，引擎值被找到）。`UP_PUT` 一如既往地采用设备自身的 P_COUNT 值。

## 1.2: 歌曲段落

INFO 广告 `57 01 4`（在 `54 01 16` 之后）：`SONG` (33) 具有操作码 4..7，其操作码 0..3 使用 section 代替 row。一个 section 指定了四个音轨各自播放的 PROJECT 插槽 (0..3 = A..D, 4 = "-": 该音轨在此处不播放任何内容) 及其重复次数 (1..16)；最多支持 16 个 sections。

| cmd | 请求参数 | 回复参数 |
| --- | --- | --- |
| 33 SONG | op 4 query; op 5 set, count 0..16, count × (slot T1, slot T2, slot T3, slot T4 (0..4), repeat 1..16); op 6 start; op 7 stop | op (4..7), rc, count, running 0/1, section 0..15, remaining repeats, count × (slot T1..T4, repeat) |

一个集合必须恰好包含 `2 + count × 5` 个参数字节；rc 与操作码 0..3 相同（1 = 无效 sections，2 = 忙碌，3..6 = 该 lane 播放的 slot 为空；静音 lane 不需要 slot，仅包含 "-" 的 song 只播放静音）。操作码 0..3 保持其含义：一个 set (op 1) 将每一行变为一个 section，并包含其 slot 上的四个音轨（此处 slot 为 4 是无效的，rc 1）；它们的回复按每个 section 列出一行，包括其 clock lane 的 slot（见下文；若所有 lane 为 "-": 0）及其重复次数，因此旧版本的编辑器可以看到 song 的顺序但看不到其 lanes，且使用该 set 会使 song 再次变为无 lane 状态。

播放：每个音轨仅读取其自身的 slot 步进 (CHANCE, RATCH, NUDGE)、自动化和 Locks、LEN / DIV / SWING / GATE 以及 QUANTIZE；声音保持当前状态。Sections 为所有四个音轨保持统一的边界：一个 section 的持续时间为其 clock lane 中第一个非 "-" 音轨（当播放时为 track 1）的 `repeat` 个循环；若所有 lane 为 "-": 则为一个 4/4 小节 (16 × 1/16)。在每个 section 开始时，所有四个音轨都从其第 1 步同步开始。一个 "-" lane 会在 section 开始时释放其序列化的 notes，且其自动化值会恢复到声音自身的数值；实时按键（live keys）仍可演奏它。在 song 播放期间，`SET` / `TRACK_PARAM` 会写入 LEN / DIV / SWING / GATE，而 QNTZ (94) 会被忽略（由 slots 设置它们；STOP 会恢复可编辑的值）。

Projects (FUN10) 在 tracks 的 steps 之后、motion 之前存储了以下 section：4 + 16 × 5 = 84 bytes（count，3 个保留位，然后每个 section 包含四个 slots 和 repeats）：68 + 4 × (104 + 2 + 5 分钟) + 84 + 388 = 3268，在 3312 处的 FM6 patches 之前还有 44 bytes 的剩余空间。FUN9 及更早版本存储行 {slot, repeat} (36 bytes)；它们作为 sections 加载，其行的 slot 上包含四个 tracks：即同一首歌曲。

## 1.5: filter TYPE, ENV SYNC

没有新的 command 或 INFO tag：P_COUNT 111 和 P_E0 103（来自 `INFO`，包含 INSERT）说明了这一点，且 `DESC` 一如既往地描述了这两者。

| id | 标签 | 取值 |
| --- | --- | --- |
| 101 | `TYPE` | enum LP BP HP，默认 LP。ANALOG 的滤波器 (Discussion #104)：状态变量滤波器的低通（与之前一致，位对位）、带通或高通输出，CUT / RES / KTR 以及所有的 cutoff 路由均保持原样。其他引擎会忽略它。在设备上：EDIT > FILTER (TYPE CUT RES KTR)，是 EDIT 2 之后的 ANALOG track 页面 |
| 102 | `ESYNC` | enum OFF ON，默认 OFF。ENV SYNC (Discussion #175)：开启时，amp envelope 的 ATK DEC REL (ids 1, 2, 4) 是 tempo（BPM 或外部 clock 的测量 tempo）的音符值，而非 1 ms .. 10 s。在设备上：ENV DEST 的 KNOB 4 |

两者都属于声音属性（出厂预设或 TOOLS INIT 会将其设置为 LP / OFF；用户预设和 library files 会存储它们）。两者都无法作为 motion 录制（`MOTION` 3 / 5 返回 rc 1），且没有 MIDI CC 可以设置它们。

当 `ESYNC` 为 ON 时，存储的 ATK DEC REL 值保持在 0..127；`DESC` 仍将其描述为时间 (TIME)，但其含义是音符值：数值 v 的名称为 `ESYNC_NAMES[v × 25 / 128]`（整数除法）的 25 个值，按由短到长的顺序排列：

`0` `1/64T` `1/64` `1/32T` `1/64D` `1/32` `1/16T` `1/32D` `1/16` `1/8T` `1/16D` `1/8` `1/4T` `1/8D` `1/4` `1/2T` `1/4D`
`1/2` `1/1T` `1/2D` `1/1` `1/1D` `2BAR` `3BAR` `4BAR`

（T 为三连音，D 为附点；在 4/4 拍的 1/384 比例中：0 4 6 8 9 12 16 18 24 32 36 48 64 72 96 128 144 192 256 288 384 576 768 1152
1536；时间为该值 × 一个 quarter / 96。）`0` 是最短的时间，对应 SYNC OFF 时的 ATK / DEC / REL 0。设备会显示这些名称，其 knob steps 每个刻度对应一个名称，并落在每个值的起始处：名称 k 对应的计算公式为 `(k × 128 + 24) / 25`（params.c 中的 `param_turn`）。当 track 的 `ESYNC` 为 ON 时，编辑器应以相同的方式显示并步进它们（并在变为 OFF 时保持原始值：该数值再次变为时间）。Attack 在该时间后达到峰值，decay（至 SUS）和 release 在此期间下降 4 0 dB。

Projects：FUN10 保持不变；由 1.5 版本写入的工程在 byte 66 处持有 111（在 FM6 patches 之前有 16 bytes 剩余，可容纳 4 个更多参数）。104 版本的 FUN10 (1.2 .. 1.4) 通过 count 加载（INSERT OFF, TYPE LP, ESYNC OFF；engine values 及其 motion 向上移动了七位）。Firmware 1.2 .. 1.4 会拒绝 111 版本的 FUN10（参数多于其持有的数量：其 slot 显示 EMPTY，通过 PUT 一个备份可以返回 rc 1）；111 的用户预设通过 count 加载到此处（去掉了那七个）。104 的 Library files 通过 label 映射：INSERT、TYPE 和 ESYNC 未设置。

## v7: 全量备份 (65-67)

INFO 广播 `42 01 caps`：bit 0 = `BACKUP_LIST` / `BACKUP_GET` (读取)，bit 1 = `BACKUP_PUT` (还原)；
此固件发送 3。请求对象名称，从不请求 Flash 地址。

| id | 对象 | 大小 |
| --- | --- | --- |
| 0 | runtime：当前正在播放的音乐，作为 FUN10 项目 (1.1: FUN9, 3648; 1.0.x: FUN8, 3584; FM6 之前的固件: FUN7, 3388) | 3840 |
| 1 | settings (palette, speaker, HOLD time, favorites, panel calibration, ...) | 设置记录的大小 |
| 2..5 | PROJECT 插槽 1..4 (FUN10; 1.1: FUN9, 3648; 1.0.x: FUN8, 3584) | 3840，若为空则为 0 |
| 6, 7 | 用户预设库 (slots 1..16, 17..32) | 库的大小，若为空则为 0 |
| 8 | the FM6 patch bank of 1.0..1.0.2 (B1..B27). Since 1.0.3 always listed empty (see below) | 3472, or 0 if empty |
| 9 | 用户预设的 FM6 patches (1.0.3; `up_fm6.c`: 每个插槽包含一个 tag 和打包后的 patch) | 3728，若无则为 0 |
| 32..34 | 用户采样插槽 1..3：header (512 bytes) 随后是 ADPCM 数据 | 512 + 数据长度，若为空则为 0 |

读取：`BACKUP_LIST` (无参数) 会停止传输，然后对 runtime 对象进行快照，并返回 `1, rc, count` (自 1.0.3 起为 13，FM6 且在 1.0.2 之前为 12，更早版本为 11)，并按照上述顺序针对每个对象返回 `id, size u32, crc u32` (CRC-32, zlib)。其他对象按其在 RAM 或 Flash 中的原始状态进行读取。随后 `BACKUP_GET` 分块读取一个对象：`id, offset u32, count lo, count hi` (count 范围 1..256，低位优先的 7 bit 对) 返回 `id, rc, offset u32, count lo, count hi` 以及以 pack7 格式编码的数据。将每个对象的 CRC 与列表进行比对；如果不同则表示设备已更改，因此需重新开始。

还原：`BACKUP_PUT` 接收 id 为 0..9 的参数（1.0.3 之前的固件：0..8，id 9 在开始时返回 rc 1 且不进行任何写入）（采样使用 `SMP_BEGIN` / `SMP_WRITE` / `SMP_END` 写入，或者使用 `SMP_ERASE` 清空插槽）。开始阶段：`0, id, size u32, crc u32`：对于 id 0，size 分别为 3840 (FUN10), 3648 (FUN9), 3584 (FUN8) 或 3388 (FUN7, FUN6)；对于 id 1，为设置记录的大小；对于 ids 2..5，为 3840, 3648, 3584, 3388 或 0（清空插槽）；对于 6 和 7，为 bank 的大小或 0；对于 8，为 3472 或 0（FM6 bank：会检查其 magic、布局以及 128 以下的所有字节）；对于 9，为 372 8 或 0（检查其 magic、版本和插槽数量；0 会清除 patches）。FUN9, FUN8, FUN7 和 FUN6 会变为 FUN10 (1.2；1.2 之前的固件在开始时会拒绝 3840 字节的项目，返回 rc 1)。
不含 id 8 的存档（在 FM6 之前写入）仍可还原；Web 编辑器可以读取所有三种类型（11, 12, 13 对象）。自 1.0.3 版本起，带有数据（1.0..1.0.2 的存档）的 id 8 不会被存储：就像更新后的首次启动一样，每个其存储 SLOT 为 B 插槽 (8..34) 且尚未拥有 patch 的 FM6 用户预设都会获得该 bank 插槽的 patch，并且会写入 id 9。因此，请在还原 8 之前先还原 6 和 7（Web 编辑器也是这么做的）；空的 id 8 会被采用并忽略 (rc 0)。因此，旧存档可以在新旧固件上均可还原；1.0.3 的存档在旧固件上仅会丢失 id 9（当设备返回 rc 1 时，Web 编辑器会跳过它）。数据：`1, id, offset u32, pack7` 配合下一个 offset（它们必须连续）且最多包含 256 个解码字节（以全速传输 256 字节的分片是没问题的，但一次只能有一个请求：参见“编辑器注意事项”；未收到回复的分片将被视为未采用：中止并重新开始该对象）。提交：`2, id`：设备会检查长度和 CRC，验证内容，然后进行写入。中止：`3, id`。id 0 会替换当前正在播放的音乐（仅限 RAM，不写入 flash）；ids 1..9 会被写入 flash（设置和预设也会同步应用）。在 commit 之前不会进行任何写入。Web 编辑器会先发送 ids 2..7 和采样，然后是 1，最后是 0。还原失败可能会导致之前的对象已完成还原；文件本身仍作为数据源。

| rc | 含义 |
| --- | --- |
| 0 | ok |
| 1 | invalid: arguments, id, size, offset, count, or an id `BACKUP_PUT` does not take |
| 2 | validation failed: CRC, length or content at commit (and a runtime object that cannot be packed) |
| 3 | stop playback first (`LIST` and `PUT` stop it themselves, and answer 3 if it does not stop in 100 ms; `GET` answers 3 while it plays) |
| 4 | flash write failed |
| 5 | stale: no `LIST` yet, the USB bus was reset, 15 s with no `PUT` request, or a project save / load reused the staging RAM (for `GET`, of id 0 only). Start again with `LIST` / `BACKUP_PUT` begin |

当 rc 不为 0 时，`BACKUP_LIST` 返回 `1, rc, 0`。当 `GET` 和 `PUT` 未接收到参数时，返回 id 127。`LIST` 会替换快照，而 `PUT` 的 begin 阶段会结束快照：begin 之后的 `GET` 会得到 rc 5。

## FM6 patches (68-71)

FM6 引擎 (12) 每个轨道播放一个 6 算子 (operator) 的 patch；其八个 EDIT 参数是其上层的宏 (macros)（ALG 0 = patch 的算法，1..32 为其他算法；FB, MLVL, MRAT, MEG, VMOD 为偏移量；DTUN；SLOT）。Patch 本身仅通过这些命令传输。INFO 在备份标签之后宣告 `46 01 nfactory nbank`（1.0.3: `46 01 08 00`; 1.0..1.0.2: `46 01 08 1B`）；不含此标签的固件没有 FM6，且不会响应 68..71。在此之后是 `53 01 caps`（live sync, v2 以上）：bit 0 = `WATCH`，在监听模式下会保留尚未推送的内容；bit 1 = 在编辑器自身的 G_ENGSEL `PRESET` / `SET` 操作后不进行 `RELOAD`。此固件发送 3。随后 (1.0.3) 为 `50 01 caps`，FM6 v2：bit 0 = 无 patch bank（SLOT 为 F1..F8 = 0..7 以及 8 = OWN；bank 目标响应 rc 3），bit 1 = 用户预设 (user presets) 携带其 patch（目标 3；备份 id 9）。此固件发送 3。不含该标签的固件具有 bank 和 SLOT 0..34 (F1..F8, B1..B27)：无论如何，编辑器都不应提供 bank。

SLOT (P_E0 + 7)，自 1.0.3 起：0..7 将该 factory patch 加载到轨道中；8 (OWN) 是轨道自身的 patch（由项目、用户预设、转换后的 DIGITAL 声音或写入轨道的 FM6_PUT 所加载的内容）。每次此类加载，当 patch 为未更改的 factory patch 时，会将 SLOT 设置为 F n，否则设置为 OWN，且不会有新内容覆盖它。将 SLOT 从 OWN 设置为 F n 会将自有 patch 暂存；将其设回 OWN 则会将其恢复。1.4.1：9..40 (B1..B32) 以相同方式加载 voice bank（见下文）中的一个 voice；对不含 voice 的 bank slot 进行 `SET` 操作会被拒绝（SLOT 回到原值：通过 `GET` 或 `CHANGED` 推送可以查看到），且设备的旋钮会跳过此类 slot。SLOT 永远不会作为 bank slot 存储：存储的 9..40（在项目、用户预设或运动记录中；1.0.2 为其 B1..B27 写入了 8..34）会作为 8, OWN 加载，并带有随之而来的 patch（DESC: SLOT 最大为 40；1.4.1 之前的固件：8）。

自 1.2 起，设备也可以编辑 patch (EDIT > OPERATOR, OP ENV, OPERATOR 2：算子的粗调/微调频率、输出电平、模式、detune、velocity 灵敏度、R1..R4 和 L1..L4)。每一次此类编辑都会写入轨道 patch 的对应字节，并将 SLOT 设置为 8 (OWN)，编辑器会将其视为任何 SLOT 变更；其持有的轨道 patch 随后可能变为陈旧：请使用 `FM6_GET`（目标 0）重新读取。传输协议中没有新内容：没有命令、参数 ID 或 INFO 标签（算子数值即是 patch，而非参数：没有 `SET`，也没有自动化）。

Patch 是通用 6 算子（6-operator）声音的 128 字节紧凑记录（即 32 声音库的记录；每个字节均为 7 位，因此直接传输，无需 pack7）。算子优先排列：每个算子占用 17 字节（R1..R4, L1..L4, break point, left / right depth, curves `LC | RC << 2`, `RS | DET << 3`, `AMS | KVS << 2`, output level, `MODE | FC << 1`, fine），随后是音高 EG 的速率与电平 (102..109)，算法 0..31 (110)，`FB | OKS << 3`，LFO 速度，delay，PMD，AMD，`SYNC | WAVE << 1 | PMS << 4`，移调 (24 = none)，以及名称 (10 个 ASCII 字节)。设备会将每个值限制在其范围内存储。

| cmd | 请求参数 | 回复参数 |
| --- | --- | --- |
| 68 FM6_GET | target, index | target, index, rc, 然后 (若 rc 为 0) 是 128 字节内容 |
| 69 FM6_PUT | target, index, 128 字节内容 | target, index, rc |
| 70 FM6_LIST | — | nfactory, nbank，然后是每个插槽的内容 (factory 优先)：used (0/1), name string ("" 若为空); 1.0.3: nbank 为 0，仅显示 factory patches |
| 71 FM6_ERASE | bank index | index, rc (1.0.3: 3, no bank) |

target:
- 0 轨道自身的 patch (index 0..3: 即其播放的内容以及 project 保存的内容)。PUT 操作会立即生效；SLOT 变为 OWN (若该 factory patch 未改变，则为 F n)，且设备不会用 factory patch 覆盖它。对运行其他引擎的轨道执行 PUT 操作会被接受，并作为其潜在的 FM6 patch 保留。当该轨道再次播放 FM6 时，音频端会根据当时发布的 patch 重新构建副本，无论期间进行了多少次 PUT 操作。常规的引擎选择可以加载预设来覆盖潜在的 patch；格式或回复均不改变。
- 1 patch bank。1.0..1.0.2: index 0..26 = flash 中的 B1..B27 (A 0x9F000, B 0xFE000; backup id 8)。自 1.0.3 起：GET、PUT 和 ERASE 会返回 rc 3 ("no bank") 且不进行任何更改；LIST 会报告 nbank 为 0。
- 2 factory patch (0..7, 仅限 GET)。
- 3 用户预设的 patch (1.0.3; index 0..31 = U01..U32)。它与记录并列保存，且仅在 patch 存储时作为 FM6 记录进行计数（重命名会保留它；改变记录的 `UP_PUT`、`UP_ERASE` 或其他存储操作会将其丢弃）。FM6 轨道的 `UP_STORE` / SAVE 会随之存储该轨道的 patch；`UP_LOAD` 则播放它。GET：若插槽中没有内容（不是 FM6 声音，或存储时未附带内容），则返回 rc 2（此时会加载 SLOT 的 factory patch，或 OWN 的 init voice）。PUT (在对记录执行 `UP_PUT` 之后)：若插槽中不是已使用的 FM6 记录，则返回 rc 1；它会写入 flash (停止传输，需预留 1 秒)。

rc: 0 表示成功, 1 表示参数错误 (未知的 target, 索引越界, 或记录不是 128 字节), 2 表示为空 (GET) 或 flash 错误 / 传输未停止 (PUT), 3 表示无 bank (1.0.3, target 为 1 且执行 ERASE 时)。

Web 编辑器（6-OP FM 标签页）导入格式如下的通用 SysEx 文件：单个音色 `F0 43 0n 00 01 1B`，155 字节的解包音色、校验和、`F7`（163 字节）；以及 32 个音色 `F0 43 0n 09 20 00`，32 x 128 字节的打包数据、校验和、`F7`（4104 字节）；校验和是数据总和的 7 位补码。同时也支持读取原始的 155 / 4096 字节文件。选择一个音色，进行编辑，并将其发送到一条轨道（target 0）；若要保留该音色，请在设备上将其 SAVE 为用户预设（或保存项目）。它支持导出单个音色。当固件包含 FM6 v2 bit 1 时，其库管理器（librarian）会读取并写入用户预设的 patch（target 3）及记录，并将其作为 `fm6`（128 个编号）保存在库文件中。

## FM6 voice bank (74-77; 1.4.1)

Flash 中包含 32 个音色，由编辑器整体写入（一个 32 音色的 SysEx 文件：其 128 字节的打包记录，符合 `FM6_PUT` 格式），在设备上通过 SLOT B1..B32 (9..40) 进行选择。加载一个音色会像 F1..F8 那样将其复制到轨道的 patch 中：此后该 patch 即为该轨道的 patch，并随项目和用户预设一起保存（`FM6_GET` target 0 会读取它），因此使用 bank 音色创建的项目在 bank 被替换后听起来是一样的。INFO 在 `57 01 4` 之后会通告 `56 01 32`（32 个音色）；不含该标签的固件不响应 74..77 命令，且拥有 SLOT 0..8。

| cmd | 请求参数 | 回复参数 |
| --- | --- | --- |
| 74 FM6B_BEGIN | — | rc. 开始传输（停止 transport；擦除一个扇区：需等待 1 s） |
| 75 FM6B_WRITE | index 0..31，128 字节数据 | index, rc. 每次传输中每个 index 最多出现一次；未写入的音色在新 bank 中为空 |
| 76 FM6B_END | name（10 个 ASCII 字节，空格填充），已写入记录的 CRC-32 (zlib) 校验值，按 index 顺序排列的每项 128 字节数据（5 × 7 bits，LSB 优先：bits 0..6, 7..13, .., 28..31） | rc, voices（设备当前 bank 持有的音色数量）。rc 0: 新 bank 已替换旧 bank（需等待 1 s） |
| 77 FM6B_LIST | — | 32, bank (1 表示存在，0 表示不存在), 其名称字符串，然后是每个音色的信息：used (0/1), 名称字符串（若为空则为 ""） |

rc: 0 ok, 1 参数错误（index 超过 31 或重复写入、记录不是 128 字节、END 不是 15 字节）, 2 CRC 不匹配（未发生变化：保留旧 bank；请使用 `FM6B_BEGIN` 重新开始）, 3 playback 未停止, 4 flash 错误（flash 失败，擦除或写入失败）, 5 no transfer（未执行 `FM6B_BEGIN`、END 已响应过，或者在两次请求间隔 10 s 无操作后，设备的 autosave 在传输过程中执行了 flash 操作：请重新开始）。

- 一个不带 WRITE 的 END（即空内容的 CRC：0）会写入一个空的 bank：每个 B 插槽均为为空。
- 旧的 bank 会一直保留，直到 END 回应 rc 0；任何时刻的断电都会留下旧的 bank 或新的 bank，绝不会出现混合状态。
- 当新 bank 到达时，bank 插槽上的 track 会将其播放过的 voice 作为自身的 patch 保留：SLOT 变为 OWN。
- 编辑器的导入（6-OP FM 标签页）：一个 32 声音文件的所有 voices，每个都像单个 voice 一样进行打包（每个值都映射到其范围内）；较短文件的空插槽不会被写入。Flash：bank 位于 0xE7000；传输首先在 autosave 的旧扇区中暂存（0xE5000 / 0xE6000），而下一次 autosave 无论如何都会覆盖该区域。

## MIDI LEARN (78-79; 1.5)

设备可以将控制器的 CC 设置为 track 上任何旋钮的参数（Discussion #170）：GLO + D4 开启 MIDI LEARN，旋转一个旋钮会选取其在所选 track 上的参数（GLO 的 KNOB 1..4：T1..T4 LEVEL），随后接收到的下一个 CC 将被绑定到该参数。最多支持 16 个 CC，每个 CC 对应一个 track (0..3) 的一个参数；无论其来自哪个 channel（MIDI IN / ROUT 忽略的 channel 保持忽略状态）以及该 channel 播放的是哪个 track；CC 0..127 的值将作为旋钮的值（且在 AUTOMATION 中记录为旋钮值）。学习后的 CC 不再进入标准的 CC map（例如，学习后的 CC74 将不再是 channel 1 上 T1 的 CUTOFF）。一个 CC 设置一个参数，且一个参数对应一个 CC：再次学习任何一方都会替换旧条目。永远不会被学习的 CC：CC0, 1, 6, 11, 32, 38, 64, 96..101, 120..127（其含义：bank select, MODW, RPN data, EXPR, pedal, data increment / NRPN / RPN, channel mode）。该 map 是设置的一部分（在断电后保留，不包含在 projects 或 user presets 中；完整的备份会随 settings 对象一起携带）；在所有旧版设置中为空。Engine 参数通过其位置进行学习 (P_E0 + k)：在更改了 engine 的 track 上，CC 会设置该 engine 的第 k 个值。INFO 在 `56 01 32` 之后会通告 `43 01 16`（16 个条目）；不带该标签的固件不会响应这两个命令。设备的 MENU > MIDI > LEARN CLEAR (OCT+: 清除所有条目) 是一个动作，而非设置：`MENU_DESC` 不提供此功能（MENU settings 的计数保持不变）；`LEARN_SET` op 2 执行相同操作。

| cmd | 请求参数 | 回复参数 |
| --- | --- | --- |
| 78 LEARN_GET | — | 16，然后是 16 × (used 0/1, CC, track, parameter id)；一个空条目为 `0 0 0 0` |
| 79 LEARN_SET | op 0 learn: 0, CC, track, parameter id; op 1 clear a CC: 1, CC; op 2 clear all: 2 | rc，然后是 LEARN_GET 的回复 |

参数 id 是此固件的 (`P_*`, 来自 `INFO` 的 P_E0)。rc: 0 已应用并保存，1 参数（未知的 op、从未学习或超过 127 的 CC、超过 3 的 track、超过 P_COUNT − 1 的 id），3 仅在 RAM 中应用（未写入 flash，写入失败），4 已应用，在传输停止时保存，5 完整（另外 16 个：需先清除一个）。对未学习的 CC 执行 op 1，对空 map 执行 op 2：rc 0，没有任何变化。设备在学习时不会通知编辑器：在需要时（例如配合设置，或在用户指示后）再次读取 map (LEARN_GET)。示例：`F0 7D 46 4C 4F 00 4A 03 62 F7` (op 0: CC74, T4, id 98: P_E0 + 2, DRUM 的 TONE，其中 P_E0 如 1.2 .. 1.4.1 中所示为 96) 响应 `F0 7D 46 4C 4F 00 10 01 4A 03 62 ... F7` (rc 0, 16 个条目，T4 id 98 上的第一个 CC74)。

## CUSTOM 调色板 (80-81; 1.6)

COLOR (MENU > DISPLAY, Discussion #239, #244) 的第 11 个值为用户的 CUSTOM 调色板。一个调色板包含五个存储的颜色，color1 color2 color3 primary secondary (1.7; 1.6 及更早版本: BG SURF TEXT THEME ACCENT)：color1 为背景，color2 为标识色（数值、曲线、选择；SURF 卡片的颜色为 color1 + 其 12%），color3 为文本，primary 为 REC 和警告，secondary 为当前激活的内容。设备通过固定的混合方式从它们派生出其他 token (SURF, MID, DIM, LINE, SEL, TANK, INK, RAISE, KEY, LANE, GRID)，对于内置调色板 (`firmware/src/gfx.c palette_set`, `tools/gen_ui_palettes.py`) 也是如此，CUSTOM 既不是 GREY 也不是 MONO（通道按原样混合）。颜色为 RGB565，每个颜色由三个 7 位字节发送：红 0..31，绿 0..63，蓝 0..31。CUSTOM 是设置的一部分（在断电后保留，不在项目或用户预设中；完整备份随 settings 对象一起携带，id 1: 最爱列表第 16 行的第 0..9 和 12 字节；byte 12 bit 2: 1.7 布局。由 1.6 存储的 CUSTOM 在 1.7 首次启动时会被读取为 color1 = BG, color2 = THEME, color3 = TEXT, primary 为红色，secondary = ACCENT；1.6 读取 1.7 的 CUSTOM 会按其原有的方式显示这五个值）。1.6 之前的固件会保留这些字节（通过该版本进行往返传输不会丢失调色板）并显示在选择 CUSTOM 之前正在使用的内置调色板（settings 的 palette 字段永远不会是 CUSTOM）。`4B 01 NCOND` 之后的 INFO 会宣传 `45 01 5`（五种颜色）；没有该标签的固件对这两个命令均不响应。

当存储了一个时，CUSTOM 是 `UI_PALETTES` 的第 11 个名称 (cmd 36: count 11, 最后一个是 "CUSTOM")，`UI_SET` id 0 占用 10 个，`UI_STATE` 的 palette 字节在使用时为 10，且 MENU 的 COLOR (`MENU_DESC` / `MENU_SET` 中的 id 0) 有 11 个值 (最大 10, 最后一个是 "CUSTOM")。当没有存储时：与之前一样为 10 个值，且 `UI_SET` 0 响应 rc 1 (count 10)。

| cmd | 请求参数 | 回复参数 |
| --- | --- | --- |
| 80 PALETTE_GET | — | flags (bit 0 为已存储，bit 1 为正在使用), 5, 然后是 5 × (r, g, b): 已存储的颜色，或者在未存储任何颜色时为正在使用的调色板 (起始位置) |
| 81 PALETTE_SET | op 0 预览: 0, 5 × (r, g, b); op 1 存储: 1, 5 × (r, g, b); op 2 移除: 2; op 3 丢弃预览: 3 | rc, 然后是 PALETTE_GET 的回复 |

Op 0 会立即显示颜色且不进行任何存储 (仅限 RAM；设备自身的 COLOR 或 op 3 会恢复正在使用的调色板；电源循环也是如此)。Op 1 会将其存储，使 CUSTOM 成为正在使用的调色板，并像 `UI_SET` 一样进行保存 (rc 0 表示已保存，3 表示仅在 RAM 中应用，4 表示在传输停止时保存)。Op 2 会移除存储的调色板 (之前的内置调色板将再次处于使用状态)。rc 1: 参数错误 (数值超出范围、未知的 op 或长度错误)。**设备接受任何颜色**，无论是否可读；是编辑器会发出警告。编辑器遵循的警告规则为 (亮度 0..25 范围，如 `firmware/src/gfx.c ux_luma` 所示：全量程颜色的 (54 R + 183 G + 19 B) / 256)：color3 与 color1 的间距至少为 128，color2 与 color1 为 80，次要色与 color1 为 64，主要色与 color1 为 64；每个内置调色板至少保留 195, 171, 135 和 147。对于无法辨认的颜色，唯一的退路是编辑器的 op 2 或设备的 MENU：长按 HOME 进入菜单，COLOR 是第一个标签页 (DISPLAY) 的第一行，旋转旋钮即可选择内置调色板。通过滑块进行的预览最多每几十毫秒发送一次 op 0；设置中的值仅随 op 1 发生变化。示例：`F0 7D 46 4C 51 01 01 02 05 03 04 0A 06 ...` 是 op 1，其中 color1 = (r 1, g 2, b 5), color2 = (3, 4, 10), ...

## 带有标签的设备偏好 v1

INFO 在现有的 `NTRK, CHAIN_ROWS` 字节之后追加 `0x55, 1, uiCaps`。
只有这个完整的带标签扩展才能启用命令 34–38。来自实验性固件的未标记字节不属于 SONG 或偏好功能。
命令 33 仍为 SONG。旧版编辑器可以忽略额外的 INFO 字节。

`uiCaps`: bit 0 为调色板 (palette)，bit 1 为字体粗细 (已弃用：自 1.0 UI 以来的固件仅有一种粗细且不再设置它)，bit 2 为 MIDI 监视器 (MIDI monitor) 预留，bit 3 为收藏夹 (favorites)。此版本声明为 9 (调色板和收藏夹)。

| cmd | 请求参数 | 回复参数 |
| --- | --- | --- |
| 34 UI_STATE | none | caps, palette, font, monitor, filter, favoriteSig u28, bankSig u28 |
| 35 UI_SET | id, value | rc, id, value, UI_STATE payload |
| 36 UI_PALETTES | none | count, count × name string |
| 37 FAV_GET | engine, start v14, count 1..32 | rc; 成功时: engine, start v14, count, count × on/off |
| 38 FAV_SET | engine, preset v14, on/off | rc; 应用时: engine, preset v14, on/off |

UI_SET ids: 0 palette (0..count-1, UI_PALETTES 的顺序为: GREY GREEN AMBER ICE VIOLET ROSE PAPER HI-CON NIGHT MONO; 1.0.2: GREY 是 1.0.1 的 MONO，MONO 是一个新的黑白调色板; 1.6: CUSTOM 最后一个，其中一个被存储), 1 font (已弃用: rc 2), 2 reserved, 3 preset filter (0 all, 1 favorites)。不支持的状态字段为 127。
两个 u28 签名均为低位在前（least-significant-first）的 7 位字节；比较它们以刷新更改过的 favorites 和 user slots。Factory 引用使用稳定的 engine/preset ids；engine NENGINES 表示一个 user slot。空的 user slot 不能被标记。Factory DRUM 音色使用相同的 favorite path。

rc 0 = 已应用并保存; 1 = 参数无效; 2 = 不支持的功能;
3 = 已应用于 RAM 但未保存 (无 flash 或写入失败);
4 = 已应用并排队在 STOP 后保存。设置写入失败将通过与 panel 相同的持久化路径进行重试。这些更改绝不会停止播放。未更改的写入不会擦除 flash。回复会回显 preference ids/values 和 favorite ranges，因此编辑器会拒绝针对不同请求的回复。

## 菜单设置 (72, 73; 1.0.4)

设备向编辑器描述其 MENU (长按 HOME) 的设置，编辑器根据接收到的信息构建其设置：编辑器中没有固定的设置列表。INFO 在 FM6 v2 标签 (`50 01 caps`) 之后通告 `4E 01 count`：包含 `count` 个项目，MENU_DESC 索引为 0..count−1。不带该标签的固件不会响应任何命令。

| cmd | 请求参数 | 回复参数 |
| --- | --- | --- |
| 72 MENU_DESC | index (0..count−1) | index, id, kind, value v14, min v14, max v14, name string，然后对于 kind 0 为 (max−min+1) 个 value-name strings，对于 kind 1 为一个 unit string；然后 (1.0.5) tab, tab-name string。超出列表的索引：index, 127 (不再有后续字节) |
| 73 MENU_SET | id, value v14 | rc, id, value v14: 写入后设备的值 (限制在 min..max 范围内) |

- **index** 是设备列表中的位置：在 1.0.5 版本之前，它是菜单的顺序；从 1.1 版本开始，新的设置会被追加（append）
  （index = id），无论它显示在哪个 tab 中，因此 index 会保留其原有的设置，而旧版编辑器会按其已知的
  位置列出这些设置。如下方的 tab 所示，每个 tab 的项目按 index 顺序排列，其显示方式与设备一致。**id**
  用于命名设置且其含义永不改变：新的设置会占用一个新的 id（仅追加），无论它出现在菜单的哪个位置。Id 的范围为 0..126；127 表示“无项目”。请通过 id 而非 index 来记忆设置。
- **kind**：0 为枚举值（该值为名称列表的索引，范围为 min..max），1 为数值（min..max，其单位紧跟在名称之后；例如 1.2 版本中的 TUNE，id 22，-50..50 "ct"，即第一个）。编辑器对于不认识的 kind 会以只读方式显示，或者完全不显示。
- 数值与协议的其他部分一样遵循 v14 标准，因此设置值可能会超过 127 或低于 0；在 1.2 版本的 TUNE 之前，所有数值均为 0..9。
- 作为 `UI_SET` 的 **rc**：0 表示已应用并保存，3 表示仅在 RAM 中应用（未写入 flash 或写入失败；将通过 settings path 进行重试），4 表示在 STOP 后应用并保存；1 表示未知的 id（会回显请求的 id 和数值，但不会发生任何变化）。超出范围的数值不会被拒绝：它会被截断（clamped），且回复中会说明设备实际采用的数值。参数长度错误则不会收到回复。1.2 版本：MIDI IN (21) 和 TUNE (22) 回复 rc 0：它们不是设置，而是当前项目的 `G_ROUTE` 和 `G_TUNE`（全局 id 为 14 和 3），通过将其作为该全局集合的一个 `SET` 来设置它们（使用 `GET` / `DUMP` 读取的是相同的值，设备在 WATCH 时会为其推送 `CHANGED`）；它们随项目保存（PROJECT SAVE，即自动保存），而非保存在 settings record 中，且加载项目时会带入其自身的值。
- MENU_SET 的应用方式与菜单的 KNOB 1 / OCT+ 应用方式完全一致（两者共用 `src/menu_items.c` 中的 `menu_put`），并通过相同的 settings record 进行保存（`settings_save`；未更改的值不会写入任何内容；MIDI IN 和 TUNE：即上述项目的值）。如果设备显示 MENU 页面，它会使用新值重新绘制。不存在推送机制：想要跟随设备端更改的编辑器需要重新读取 MENU_DESC（例如在打开其 settings page 时）。
- CALIBRATION、INFO (1.2) 和 ABOUT 没有数值且不提供设置。COLOR (id 0) 与 `UI_SET` id 0 是同一个设置。
- **tab** (1.0.5)：MENU 在 tab 中显示其设置（在设备上通过 ALGORITHM 在它们之间切换）。在名称（kind 0）或单位（kind 1）之后，回复会携带项目的 tab 信息：其 index（0..，设备的 tab 顺序，从左到右）及其名称（≤ 12 个字符）。想要显示设备分组结构的编辑器会按 tab 分组显示项目，每个 tab 内的项目按 index 顺序排列；tab 名称与项目名称一样来自设备。固件 1.0.4 在名称后即结束回复：没有 tab 信息（将所有项目显示为一个列表）。为 1.0.4 编写的编辑器仅读取名称并忽略后续内容，因此 tab 对其没有影响。Tab index 不是 id：某个项目在后续固件中可能会移动到另一个 tab，且可能会增加新的 tab（例如 1.2 版本中，MIDI，index 3，在 SYSTEM 之前引入，而 SYSTEM 的 index 从 3 变为了 4）；请通过 id 记忆设置，并根据设备提供的名称显示 tab。一个 tab 可能包含没有数值且不提供设置的项目（当前固件：SYSTEM 还包含 CALIBRATION、INFO 和 ABOUT）。
  对于编辑器无法识别的 kind，它将无法找到对应的 tab（因为它不知道该 kind 的字节含义）。

以下是翻译后的 Markdown 文档：

此固件 (count 33; tabs 0 DISPLAY, 1 CONTROL, 2 AUDIO, 3 MIDI, 4 SYSTEM (1.2; before: 3 SYSTEM); 1.0.5 had the first 12, 1.1 the first 15, 1.2 before SCALE LEDS the first 16, before SCREEN OFF the first 17, 1.1.5 the first 18, 1.2 before MIDI IN the first 21, 1.2 the first 23, 1.3 / 1.4 the first 24, 1.5 / 1.5.1 the first 25, 1.5.5 .. 1.6 the first 32; a FELUCCA_CPU2=0 build of 1.6.1 too):

| index | id | name | kind | values (min 0) | default | tab |
| --- | --- | --- | --- | --- | --- | --- |
| 0 | 0 | COLOR | 0 | 0..9: GREY GREEN AMBER ICE VIOLET ROSE PAPER HI-CON NIGHT MONO (顺序为 `UI_PALETTES`)；1.6: 当存储了一个自定义颜色时，支持 10 种 CUSTOM (CUSTOM 调色板, cmds 80, 81) | GREY | 0 DISPLAY |
| 1 | 1 | STYLE | 0 | 0 FLAT, 1 LINE | FLAT | 0 DISPLAY |
| 2 | 2 | LARGE | 0 | 0 OFF, 1 ON | OFF | 0 DISPLAY |
| 3 | 3 | ANIM | 0 | 0 ON, 1 OFF, 2 IDLE (1.2: ON 加上 LED 的待机动画；旧版固件：最大为 1) | ON | 0 DISPLAY |
| 4 | 4 | LEDS | 0 | 0 OFF, 1 DIM LO, 2 DIM HI, 3 INV (按菜单步进顺序，由最暗到最亮)；1.5.6 (#212): 4 INV LO, 5 INV HI (INV 模式下待机 LED 保持稳定的低亮度：追加功能) | DIM HI | 0 DISPLAY |
| 5 | 5 | HOLD | 0 | 0 "0.3 s", 1 "0.4 s", 2 "0.5 s", 3 "0.6 s" | 0.4 s | 1 CONTROL |
| 6 | 6 | KNOB ACCEL | 0 | 0 OFF, 1 ON | OFF | 1 CONTROL |
| 7 | 7 | FX LATCH | 0 | 0 OFF, 1 ON | OFF | 1 CONTROL |
| 8 | 8 | BPM LOCK | 0 | 0 OFF, 1 ON | OFF | 1 CONTROL |
| 9 | 9 | SPEAKER EQ | 0 | 0 FLAT, 1 LOWCUT, 2 BASS+ | FLAT | 2 AUDIO |
| 10 | 10 | USB LEVEL | 0 | 0 MASTER, 1 FIXED | MASTER | 2 AUDIO |
| 11 | 11 | USB SERIAL | 0 | 0 ON, 1 OFF | ON | 4 SYSTEM (最高至 1.2 的 MIDI tab: 3) |
| 12 | 12 | CLICK | 0 | 0 OFF, 1 REC, 2 ON (1.1) | OFF | 2 AUDIO |
| 13 | 13 | CLICK LEVEL | 0 | 0 LOW, 1 MID, 2 HIGH (1.1) | MID | 2 AUDIO |
| 14 | 14 | COUNT-IN | 0 | 0 OFF, 1 "1 BAR", 2 "2 BARS" (1.1) | OFF | 2 AUDIO |
| 15 | 15 | RESTORE LAST | 0 | 0 ON, 1 OFF (1.2) | ON | 4 SYSTEM (最高至 1.2 的 MIDI tab: 3) |
| 16 | 16 | SCALE LEDS | 0 | 0 OFF, 1 ON (1.2) | OFF | 1 CONTROL |
| 17 | 17 | SCREEN OFF | 0 | 0 NEVER, 1 "5 MIN", 2 "15 MIN", 3 "30 MIN", 4 "60 MIN" (1.1.5) | NEVER (1.1.5.1; 1.1.5: 30 MIN) | 0 DISPLAY |
| 18 | 18 | SCOPE | 0 | 0 OUT, 1 MIX (1.2) | OUT | 0 DISPLAY |
| 19 | 19 | STEP PREVIEW | 0 | 0 OFF, 1 ON (1.2) | OFF | 1 CONTROL |
| 20 | 20 | CHORD ENTRY | 0 | 0 HOLD, 1 ADD (1.2) | HOLD | 1 CONTROL |
| 21 | 21 | MIDI IN | 0 | 0 CH1-4, 1 SEL, 2 CH5-8, 3 CH9-12, 4 CH13-16 (1.2: 项目的 `G_ROUTE`, 全局 14), 5 TRACK (1.5.5) | CH1-4 | 3 MIDI |
| 22 | 22 | TUNE | 1 | -50..50, 单位 "ct" (1.2: 项目的 `G_TUNE`, 全局 3, 音分) | 0 | 2 AUDIO |
| 23 | 23 | HOME | 0 | 0 SCOPE, 1 TRACKS (1.3), 2 LEVELS (1.5; 旧版：最大为 1) | SCOPE | 0 DISPLAY |
| 24 | 24 | HELP | 0 | 0 OFF, 1 ON (1.5) | OFF | 4 SYSTEM |
| 25 | 25 | SELECT | 0 | 0 BPM, 1 PAGE (1.5.5); 1.5.6 (#84): 2 MODW (所选轨道的调制轮, CC1 输出), 3 VEL (按键力度) | BPM | 1 CONTROL |
| 26 | 26 | T1 CHANNEL | 0 | 0..15 "1".."16", 16 OMNI, 17 OFF (1.5.5: 项目的 MIDI IN TRACK) | 1 | 3 MIDI |
| 27 | 27 | T2 CHANNEL | 0 | 同 T1 CHANNEL | 2 | 3 MIDI |
| 28 | 28 | T3 CHANNEL | 0 | 同 T1 CHANNEL | 3 | 3 MIDI |
| 29 | 29 | T4 CHANNEL | 0 | 同 T1 CHANNEL | 4 | 3 MIDI |
| 30 | 30 | AUTO SELECT | 0 | 0 OFF, 1 ON (1.5.5) | OFF | 3 MIDI |
| 31 | 31 | SCREEN WAKE | 0 | 0 +MIDI, 1 PANEL (1.5.5) | +MIDI | 3 MIDI |
| 32 | 32 | 2ND CORE | 0 | 0 OFF, 1 ON (BETA) (1.6.1, Discussion #141: 第二核心负责渲染部分组件; 自下次开机生效) | OFF | 4 SYSTEM |

设备的 AUDIO 选项卡显示 SPEAKER EQ、USB LEVEL、CLICK、CLICK LEVEL、COUNT-IN 和 (1.2) TUNE (索引 9, 10, 12, 13, 14, 22)。
CLICK：传输运行时的节拍器：OFF、REC（当轨道处于待录音状态时）、ON（始终开启）；CLICK LEVEL：其电平；COUNT-IN：在停止状态下从 PLAY 开始，如果轨道处于待录音状态，则先进行相应小节数的预备计数（仅限内部时钟）。节拍声会进入耳机/扬声器，绝不会进入 USB 音频或录音中（请参阅 README: Metronome and count-in）。即时生效，与设备上的操作一致。

RESTORE LAST (id 15, 1.2; SYSTEM 选项卡显示 USB SERIAL 和 RESTORE LAST，索引 1 1 和 15，随后是 CALIBRATION、INFO 和 ABOUT)：ON（默认值）
在设备停止且空闲时，将自动保存中的音乐保持原样，并在开机时恢复；OFF 则不进行自动保存，并以开机音效开始。 (请参阅 README: Restore the last session)。

SCALE LEDS (id 16, 1.2, Discussion #127; CONTROL 选项卡显示 HOLD、KNOB ACCEL、FX LATCH、BPM LOCK 和 SCALE LEDS，索引 5..8 和 16)：ON 会在层级之外的按键 LED 上显示所选轨道的音阶 (请参阅 README: Key LEDs)。即时生效。

SCREEN OFF (id 17, 1.1.5; DISPLAY 选项卡显示 COLOR、STYLE、LARGE、ANIM、LEDS 和 SCREEN OFF，索引 0..4 和 17)：在面板上（按钮、按键、旋钮；非编辑器；1.5.5 版本：配合 SCREEN WAKE +MIDI, id 31, 默认值，一个 MIDI IN note-on 也会触发计数并播放）长时间无输入后，屏幕及其背光会关闭，而声音、序列器、MIDI 和 USB 仍保持运行；下次触摸会唤醒屏幕且不执行其他操作。NEVER 会使其保持开启。更改设置后即时生效（例如将 MENU_SET 设置为 5 MIN 不会立即关闭屏幕）。即时生效。

SCOPE (id 18, 1.2, Discussion #165; DISPLAY 现在显示 COLOR、STYLE、LARGE、ANIM、LEDS、SCREEN OFF 和 SCOPE，索引 0..4, 17, 18)：绘制 HOME 示波器所绘制的内容。OUT（默认值，与之前相同）显示 MASTER 之后的音频，因此它会随音量减小而缩小；MIX 显示 MASTER 之前（以及 FX 层、SPEAKER EQ 和限制器之前）的混音，其顶部大小由 MASTER 的大小决定，无论旋钮如何调节。节拍器的点击声不包含在内。即时生效。

STEP PREVIEW (id 19, 1.2, Discussion #169) 和 CHORD ENTRY (id 20, 1.2, #155; CONTROL 现在显示 HOLD、KNOB ACCEL、FX LATCH、BPM LOCK、SCALE LEDS、STEP PREVIEW 和 CHORD ENTRY，索引 5..8, 16, 19, 20)。STEP PREVIEW ON：在传输停止时，于 SEQ > STEP（钢琴卷帘窗和 DRUM 网格）中，使用 KNOB 1 或 PRESETS（或网格的翻页键）移动光标时，会在所到达的步进处通过该轨道的音色播放一次（以该轨道的 GATE 为 1/16）；绝不在播放时触发，且绝不会写入。CHORD ENTRY ADD：在步进录音中（STEP 模式，停止状态，轨道处于待录音状态），每个按键会将音符添加到光标步进处（最多 4 个），如果该音符已存在则将其移除，松开按键不会移动光标（KNOB 1 / PRESETS 会移动光标）；HOLD（默认值）是指同时按住按键来写入步进并继续移动，与之前一致。编辑器自身的步进编辑 (`STEP_SET`) 不受这两者影响。即时生效。

MIDI IN (id 21, 1.2; MIDI 选项卡，其唯一行) 和 TUNE (id 22, 1.2; AUDIO 的最后一行)：项目的 MIDI IN 路由和调音，在 GLO > SYSTEM (ROUT) 和 GLO > GLOBAL (TUNE) 中编辑（更新至 1.1.5），其数值与全局参数 14 和 3 相同（参见上文的 Global ids 和 rc）。TUNE 是第一种 kind 1 项目：数值，最小值 -50 (`4E 3

MIDI IN (id 21, 1.2; MIDI 选项卡，其唯一行) 和 TUNE (id 22, 1.2; AUDIO 的最后一行)：项目的 MIDI IN 路由和调音，在 GLO > SYSTEM (ROUT) 和 GLO > GLOBAL (TUNE) 中编辑（更新至 1.1.5），其数值与全局参数 14 和 3 相同（参见上文的 Global ids 和 rc）。TUNE 是第一种 kind 1 项目：数值，最小值 -50 (`4E 3F`)，最大值 50 (`32 40`)，名称，然后是单位 "ct"（无数值名称），接着是选项卡。立即生效（MIDI IN：一个变化的块会释放它所持有的音符，就像旋钮一样；TUNE：下一个声音块）。

T1..T4 CHANNEL (ids 26..29, 1.5.5, #202; MIDI IN 之后的 MIDI 选项卡)：每个 MIDI IN TRACK 的通道，项目的设置与 MIDI IN 类似 (rc 0: 保存在项目中，而非设置记录中)。数值 0..15 代表通道 1..16，16 为 OMNI（任何没有轨道对应的通道），17 为 OFF（该轨道不接收任何信号）；第 k 个轨道的默认通道为通道 k (数值为 k - 1)。它们仅与 MIDI IN TRACK (数值 5) 进行路由；否则设备会将其显示为暗淡状态。立即生效：旧通道所持有的音符会被释放。

AUTO SELECT (id 3 30, 1.5.5, #208; T4 CHANNEL 之后的 MIDI 选项卡；一项设置，与其他设置一同保存)：开启时，进入未选中轨道的 MIDI IN 音符会自动选中该轨道，除非所选轨道在最近 250 ms 内有音符（两个轨道同时演奏，跨轨道的和弦：选择保持不变）或者上一次此类切换发生在不到 250 ms 前；此功能绝不会与 MIDI IN SEL 同时作用，也不会在设备菜单或图层 (layer) 开启时作用。编辑器会像处理任何轨道变化一样接收通知。无论设置如何，MIDI IN 音符都会使其轨道的数字垫 (cushion) 亮起约 90 ms（位于页眉，HOME TRACKS / LEVELS, MIXER）。

SCREEN WAKE (id 31, 1.5.5; AUTO SELECT 之后，LEARN CLEAR 之前的 MIDI 选项卡；DISPLAY，即 SCREEN OFF 所在处，包含八行；一项设置，与其他设置一同保存)：用于唤醒 SCREEN OFF (id 17) 并保持屏幕常亮。+MIDI (0, 默认值) 指的是在播放轨道的通道上接收到的 MIDI IN note-on（无论是 USB 还是 TRS），同时也包括面板 (panel) 的操作：它会重置空闲时间，唤醒黑屏并进行播放（不同于按键，按键的唤醒按下动作会被忽略）。时钟 (Clock)、CC、音高弯曲 (pitch bend)、触后 (aftertouch)、note-offs、程序变更 (Program Change)、SysEx（包括编辑器的）以及没有任何轨道接收到的通道均不计入其中。PANEL (1) 仅指面板，与截至 1.5.1 的版本一致。当 SCREEN OFF 设置为 NEVER 时，一切都不会改变。这是设置记录的一部分（MENU 的 1.2 flags byte，第 5 位，针对 PANEL 设置为 1：每个旧版记录都会读取 +MIDI；旧版固件会保留并忽略它）。立即生效。

项目中的 MIDI IN TRACK (FUN10, 无格式变化)：FM6 patch (`PROJ_MIDI_OFF` = 3309) 之前的 16 个备用字节中的最后 3 个，24 位小端序。第 5k..5k+4 位：存储的第 k 个轨道的通道，0..15 = 通道 (k + v) mod 16（因此 0，即每个旧项目所持有的值，是通道 k + 1），16 为 OMNI，17 为 OFF (18..31: 读取为 0)；第 23 位：MIDI IN 为 TRACK（此时全局参数 14 持有备用块，参见 Global ids）。与其他部分一样，受项目的哈希值保护。

示例（十六进制字节）：`F0 7D 46 4C 48 04 F7` 请求索引 4；回复为
`F0 7D 46 4C 48 04 04 00 02 40 00 40 03 40 4C 45 44 53 00 4F 46 46 00 44 49 4D 20 4C 4F 00 44 49 4D 20 48 49 00 49 4E 56 00 00 44 49 53 50 4C 41 59 00 F7`
是索引 4，id 4，kind 0，value 2 (`02 40`)，min 0 (`00 40`)，max 3 (`03 40`)，"LEDS"，然后是 "OFF" "DIM LO"
"DIM HI" "INV"，接着是 tab 0 "DISPLAY"（1.0.4 固件：相同的回复，但不含 `00 44 49 53 50 4C 41 59 00`）。`F0 7D 46 4C 49 04 03 40 F7` 将 LEDS 设置为 INV 并回答 `F0 7D 46 4C 49 00 04 03 40 F7` (rc 0)。
`F0 7D 46 4C 49 00 32 40 F7` (COLOR 50) 回答 `F0 7D 46 4C 49 00 00 09 40 F7`（被限制为 9，MONO）。
`F0 7D 46 4C 49 0E 01 40 F7` 将 COUNT-IN 设置为 1 BAR 并回答 `F0 7D 46 4C 49 00 0E 01 40 F7` (1.1)。
`F0 7D 46 4C 49 16 74 3F F7` (TUNE -12) 回答 `F0 7D 46 4C 49 00 16 74 3F F7` (rc 0, 1.2)。
`F0 7D 46 4C 48 20 F7` 回答 `F0 7D 46 4C 48 20 7F F7`（没有索引 32；SCREEN WAKE 之前的 1.5.5 版本：超过 30 的没有，为 `1F`；1.5 / 1.5.1 版本：超过 24 的没有，为 `19`；1.3 / 1.4 版本：超过 23 的没有，为 `18`；1.2 版本：超过 22 的没有，为 `17`；MIDI IN 之前：超过 20 的没有，为 `15`；SCOPE 之前：超过 17 的没有，为 `12`；SCREEN OFF 之前：超过 16 的没有，为 `11`；SCALE LEDS 之前的 1.2 版本：超过 15 的没有，为 `10`；1.1 固件：超过 14 的没有，为 `0F`；1.0.5 版本：超过 11 的没有，为 `0C`）。

HOME (id 23, 1.3, Discussions #112 / #134; DISPLAY 现在显示 COLOR, STYLE, LARGE, ANIM, LEDS, SCREEN OFF, SCOPE 和
HOME, 索引 0..4, 17, 18, 23)：设备 HOME 页面在其四个卡片下显示的内容。SCOPE（默认，与之前相同）
示波器；TRACKS 将四个轨道作为行显示：每个轨道的 cushion、引擎图标和声音名称，正在播放的 pattern 页面的 16 个 step（LEN > 16 时：播放头所在的页面，停止在所选轨道的游标页面；每页一个点），一个 MUTE 徽章，输出电平表；高亮显示所选轨道行。仅外观发生变化：HOME 的旋钮、ALGORITHM 和 HOME 按钮的功能与 SCOPE 模式下一致。保留在设置记录中（其自身的字节；旧固件读取该值时会将其识别为 SCOPE）。立即生效。1.5 (#134)：LEVELS (2)，TRACKS 的行使用 KNOB 1..4 来代替所选轨道引擎的四个，显示 T1..T4 的 LEVEL（GLO 层的旋钮）。1.5 之前的固件将其读取为 SCOPE。

HELP (id 24, 1.5, Discussion #156; SYSTEM 现在显示 USB SERIAL, RESTORE LAST 和 HELP, 索引 11, 15, 24，然后是
CALIBRATION, INFO 和 ABOUT)：ON 模式下，页面打开时会在页脚显示一个简短的提示（按键名称和几个单词），持续约 2 秒，并在 quick layer 的地图下方显示第二行页脚。OFF（默认）不显示任何内容。属于设置记录的一部分（MENU 的 1.2 flags 字节，第 3 位；旧固件会保留它但忽略它）。立即生效。

SELECT (id 25, 1.5.5, Discussion #188; CONTROL 现在显示 HOLD, KNOB ACCEL, FX LATCH, BPM LOCK, SCALE LEDS, STEP PREVIEW, CHORD ENTRY 和 SELECT, index 5..8, 16, 19, 20, 25): SELECT 旋钮的作用。BPM（默认值，与之前相同）设置节拍（如其名，为 BPM LOCK）；PAGE 循环切换显示的系列页面，其按钮的操作效果为向右 (right) 或向左 (left) 翻页；HOME, MIXER 和 CLOCK 为一轮循环。配合 PAGE 使用时，节拍为 GLO + SELECT, HOME > CLOCK 的 KNOB 1 和 GLO 的 TAP；此时 BPM LOCK 不起作用。设置记录的一部分（MENU 的 1.2 标志字节，第 4 位；旧版固件会保留并忽略它）。立即生效。

**USB SERIAL (id 11).** 菜单在关闭时应用此设置；MENU_SET 在其响应约 200 ms 后应用 (`usb_serial_apply`)，因此响应先发出（如果设备在此时显示 MENU：即在关闭时）。任何更改（ON <-> OFF；设置其已有的值不会产生任何效果）都会重新枚举整个设备：它会从总线上脱离（其 D+ 上拉电阻断开）并带着其他描述符重新连接，因此 USB-MIDI、USB audio 和串口控制台 (serial console) 都会消失并重新出现。在设备端，间隔约为 25 ms 加上一次主循环周期 (`usb_retry`, `usb_start`)，或者在上一秒重新枚举时长达 1 s；随后主机会对连接进行去抖 (>= 100 ms)，重置并枚举设备。在 macOS (CoreMIDI) 上测得：OFF -> ON，响应时间约为 ~0.04 s，设备消失时间约为 ~0.3 s，MIDI 端口消失时间约为 ~0.57 s，并在 ~1.15 s 时恢复；ON -> OFF，串口在 ~0.6 s 时消失，而 MIDI 端口完全没有观察到消失（因此不要等待断开连接事件：在实际更改后，请等待 ~1.5 s 并重新打开）。编辑器在此窗口内发送的内容会丢失，`WATCH` 会随总线重置而结束（重新连接后请再次发送 `INFO` 和 `WATCH`），且正在进行的备份会返回 rc 5 (stale)。

## AutoJam FM-1 USB

命令 111 不带参数，返回格式版本、播放/录制/等待标志、当前位置、两个乐句计数、主奏音高以及已存音符数，随后每个音符占三个字节。命令 112 可无参数查询。停止播放时可传入风格 (0–16)，并可追加进行 (0–5)，临时切换以便试听。回复依次为风格、播放标志、速度（两个七位字节，低位在先）、最近一轮播放的总步数、最大调度延迟（毫秒）、延迟超过 5 毫秒的步数，以及进行编号。三个计数各占五个七位字节，低位在先。

113 查询五度圈的最近画面。可传页号 0–4 切换页面（4 为月兔）。回复依次为页号、已画帧数（两个七位字节，低位在先）、根音音级、当前可见槽位、手弹与主奏音级位图（各两个七位字节，低位在先）。

743 的命令 112 另支持停播时传入四个字节：风格、进行、速度低七位、速度高七位。速度范围为 40–220 BPM，此试听不写入 D 槽。
