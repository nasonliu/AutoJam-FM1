<!-- SPDX-License-Identifier: GPL-3.0-only -->
# 轮询式 TRS UART 接收事件

[简体中文](trs-uart-events.zh-CN.md) · [English](trs-uart-events.md)

在 WL82 上，仅当 RX pending (bit 14) 或 overtime pending (bit 11) 置位时才读取一批接收数据。AC79NN SDK V1.2.1_2023-12-13 中 `cpu/wl82/liba/cpu.a` 里的 `uartx_isr` 针对这些事件进行门控，并使用序列 RDC, `csync`, combined pending clear, HRXCNT。此轮询实现保留了该顺序并保持 UART 中断禁用状态。CON0, CON1, BAFD 和 HRXCNT 的 16 位宽度由 SDK 的 WL82.h 定义；DMA 地址和阈值仍为 32 位。

事件之外的 HRXCNT 值不被记录为新的一批数据。如果它保留了之前的计数，再次消费它会导致软件读取器超过实际生成的字节数。此回归测试刻意模拟了这种允许的无事件值；它并不模拟未记录的硅片锁存/确认 (latch/ack) 竞态。

RXCNT 是事件阈值，与环形缓冲区的回绕地址无关。每 32 字节请求一次事件，而不是仅在满 128 字节的环形缓冲区时请求，从而在现有轮询因渲染而延迟时为新到达的数据留出空间。这与更改 TIMER5 轮询 UART 的时机是互补的：它不会改变定时器、MIDI 时间戳、MIDI 解析器、合成器参数、声音存储或中断优先级。

`tests/uart_dma_test.c` 在生产 HAL 和解析器周围替换了寄存器访问。它检查 pending/empty 轮询、精确的数据包顺序、部分消息、回绕、运行状态和实时性。其旧版控制会重现陈旧的回放；修正后的路径必须在连续/延迟轮询的情况下保留所有数据包。完整运行器会在常规模式以及严格的 ASan/UBSan 下执行它，且不包含通用的 DSP 排除项。主机结果并非物理时序或吞吐量的认证。来自组合候选方案的硬件观测结果并不证明单个封装、最大 MIDI 速率或唯一的硅片根本原因。

SDK 源码：https://gitee.com/Jieli-Tech/fw-AC79_AIoT_SDK/tree/AC79NN_SDK_V1.2.1_2023-12-13
