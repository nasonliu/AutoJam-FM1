# 为 Felucca 做贡献

[简体中文](CONTRIBUTING.zh-CN.md) · [English](CONTRIBUTING.md)

Felucca 仅针对 M-VAVE FM-1 进行维护。其他设备的端口支持和插件加载功能请求不在本项目范围内。贡献可能会被拒绝，且不承诺进行持续维护。

感谢您的帮助！为了便于跟进，请使用正确的渠道：

| 内容 | 渠道 |
|---|---|
| 您可以复现的 Bug | [Issues](https://github.com/hugelton/Felucca/issues/new/choose): 每个 Bug 请提交一个 Issue |
| 功能想法或请求 | [Discussions › Ideas](https://github.com/hugelton/Felucca/discussions/categories/ideas) (不保证一定会添加) |
| 使用方法或工作原理 | [Discussions › Q&A](https://github.com/hugelton/Felucca/discussions/categories/q-a) |
| Fork、模组、音乐、演示 | [Discussions › Show and tell](https://github.com/hugelton/Felucca/discussions/categories/show-and-tell) |
| 其他任何事项 | [Discussions › General](https://github.com/hugelton/Felucca/discussions/categories/general) |

以 Issue 形式提交的功能请求将被移至 Discussions 或关闭。

## 报告 Bug

请包含 Felucca 版本（按住 HOME > ABOUT）、如果涉及编辑器或安装程序，请提供您的计算机操作系统和浏览器、复现步骤、您的预期结果以及实际发生的情况。照片或短视频会有所帮助。

## Pull requests

欢迎提交 Pull request，包括 AI 辅助的 PR，所有 PR 都遵循相同的标准：

- 保持规模较小且专注于单一事项；
- 确保您理解该更改并能够对其进行解释；
- 在真实的 FM-1 上进行测试；
- 运行 `tests/run_tests.sh`（参见 [BUILDING.md](BUILDING.md)）；
- 新文件必须携带 GPL-3.0-only SPDX 头部。

通过做出贡献，即表示您同意您的贡献是在 GPL-3.0-only 许可下授权的。

ANALOG、LOFI、TRIO、WHEEL、NOISE 和 PHASE 引擎及其共享的代码（`firmware/engines/`，一个 git 子模块）位于 [Felucca-Engines](https://github.com/hugelton/Felucca-Engines) 中，采用 MIT 许可：对它们的更改应作为该仓库的 pull request 提交至那里。

Web 编辑器和安装程序位于 [Felucca-WebApp](https://github.com/hugelton/Felucca-WebApp)。
