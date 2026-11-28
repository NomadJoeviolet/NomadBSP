# TI 平台（未实现）

本目录是 BSP 的厂商平台扩展点。`board.cmake` 选择 `BSP_PLATFORM TI` 时，`CMakeLists.txt` 会明确报告尚未实现。

一个厂商平台需要提供以下内容（参照 `BSP/platform/ST`）：

| 内容 | 说明 |
| --- | --- |
| `CMakeLists.txt` | 平台入口：接入厂商 SDK/代码生成物，收集 `common/` 与所选系列的源码，加入系列 include 目录 |
| `*_traits_platform.hpp` | 逻辑端口到 `bsp::Backend<Platform, Series, Kind, Id>` 的默认映射，供 `BSP/interface/peripheral/*/..._traits.hpp` 包含 |
| `common/` | 各外设 `Backend` 特化（满足 `BSP/interface/peripheral/*/backend_concept.hpp`）及厂商状态码到 `bsp::Status` 的映射 |
| `series/<series>/` | 系列 SDK 头与系列标签、系列级适配文件 |
| `series/<series>/device/<device>/` | 芯片启动文件、链接脚本（含 `.nomados_init` 初始化表）与 `memory.hpp` |
| `bsp::Cpu`、`bsp::initCore()`、`bsp::initPeripherals()` | `BSP/interface/core/cpu.hpp` 与 `BSP/interface/core/startup.hpp` 的实现 |

新增平台后，在 `board.cmake` 中填写 `BSP_PLATFORM`、`BSP_SERIES`、`BSP_DEVICE` 与 CPU 元数据，并在
`NomadOS/rtos/platform/<rtos>/port/` 中为新的 CPU 组合加入已验证的内核 port 映射。
