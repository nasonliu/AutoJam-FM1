<!-- SPDX-License-Identifier: GPL-3.0-only -->
# 有符号音频缩放与相位缠绕

[简体中文](signed-audio-arithmetic.zh-CN.md) · [English](signed-audio-arithmetic.md)

严格模式下的 UBSan 会暴露 DC blocker、low-cut 滤波器、FM6 velocity 与 sine-LFO 缩放以及 PHYS 输出中负音频/反馈值的左移问题。请将这些受限的 2 的幂次缩放替换为乘法。保留现有的算术右移、误差反馈值和参数范围。

FM6 调制与反馈也可能跨越有符号相位边界进行累加。在转换回有符号相位表示之前，通过 `uint32_t` 执行这些加法运算，以匹配相位累加器现有的无符号缠绕行为。预设、系数、分配（voice allocation）或持久化格式均不发生变化。

`tests/signed_audio_scaling_test.c` 冻结了 DC/low-cut 余数以及 FM6 velocity/LFO 结果，并包含了来自原始 1.6.1 实现的两个相位边界音频哈希值。`tests/phys_signed_test.c` 激励实际的 PHYS 轨道，并将其正负采样与原始渲染哈希进行比对。两者均可在不使用排除项或恢复机制的情况下，在严格的 ASan/UBSan 环境下正常运行。原始用例在未更改的基准线上会重现 sanitizer 失败。

这些针对性的检查是对现有渲染、目标预算以及单核/双核回归测试的补充。它们并不声称每个 DSP 路径都完全没有未定义行为。LOFI 属于独立的 Felucca-Engines 仓库；此补丁中其源码及 engine 子模块的提交（pin）均未发生变化。
