# NomadBSP

`NomadFrame` 固件体系的板级支持与跨系列硬件抽象层（Board Support Package）

[![C++23](https://img.shields.io/badge/C%2B%2B-23-blue)](https://en.cppreference.com/w/cpp/23)
[![MCU](https://img.shields.io/badge/STM32-11%20Series-03234B)](platform/ST/series)

NomadBSP 对上层操作系统保持零代码依赖（不包含任何 `NomadOS` 头文件），通过 C++23 Concepts 与静态 `PortTraits` 导出无虚函数开销的统一硬件后端接口，并提供 STM32CubeMX 生成工程的只读无侵入构建接入。

## 目录结构

```text
NomadBSP/
├── board/                      # 内置标准参考板配置（如 dm_mc02_h723、stm32g474cbt6）
│   └── <board_name>/
│       ├── board.cmake         # 硬件事实声明（芯片、内核、FPU、启动与链接脚本词干）
│       └── generated/          # CubeMX 原生生成目录（构建期只读接入）
├── cmake/
│   ├── select_board.cmake      # 板卡优先级寻址（App/board/<name> 优先，回退至 BSP/board/<name>）与切板锁定
│   ├── toolchain/              # 交叉编译工具链定义与切换保护（gcc-arm-none-eabi，预留 armclang / iar-arm）
│   ├── linker.cmake            # 启动文件与链接脚本来源选择（FRAMEWORK / BOARD）及工具链解析
│   ├── cube.cmake              # CubeMX 只读接入、RTOS 拦截、时基推导与外设可用掩码导出
│   └── cube_split_main.cmake   # 构建期从 Cube main.c 自动派生 bsp_init.c
├── interface/                  # 跨厂商硬件接口契约（不依赖任何厂商 HAL 头）
│   ├── types.hpp               # 公共状态码 bsp::Status 与传输模式 bsp::TransferMode
│   ├── core/                   # CPU 原语（bsp::Cpu）、启动分段入口（initCore / initPeripherals）与段属性宏
│   └── peripheral/             # 外设后端 Concept 与逻辑端口 Traits（can / fdcan / uart / usrt / spi / i2c）
├── platform/                   # 芯片厂商实现
│   ├── ST/                     # STM32 11 大系列统一后端与型号启动/链接脚本
│   └── TI/                     # TI 平台扩展预留目录
├── bsp.hpp                     # BSP 公共汇总头文件
└── CMakeLists.txt              # 平台路由构建入口
```

## 平台与外设支持列表

STM32 平台后端根据当前型号的 CMSIS 头文件与 HAL 模块启用状态在编译期自动裁剪可用实例：

| 芯片系列 | CPU 内核 | `Cpu` (DWT/中断掩码) | `Uart` (`1..12`) | `Usrt` (`1..12`) | `Spi` (`1..6`) | `I2c` (`1..6`) | `Can` (`bxCAN 1..3`) | `Fdcan` (`1..3`) |
| :--- | :--- | :---: | :---: | :---: | :---: | :---: | :---: | :---: |
| **STM32F0** | Cortex-M0 | 支持 | 支持 | 支持 | 支持 | 支持 | 支持 | - |
| **STM32F1** | Cortex-M3 | 支持 | 支持 | 支持 | 支持 | 支持 | 支持 | - |
| **STM32F2** | Cortex-M3 | 支持 | 支持 | 支持 | 支持 | 支持 | 支持 | - |
| **STM32F3** | Cortex-M4F | 支持 | 支持 | 支持 | 支持 | 支持 | 支持 | - |
| **STM32F4** | Cortex-M4F | 支持 | 支持 | 支持 | 支持 | 支持 | 支持 | - |
| **STM32F7** | Cortex-M7 | 支持 | 支持 | 支持 | 支持 | 支持 | 支持 | - |
| **STM32G0** | Cortex-M0+ | 支持 | 支持 | 支持 | 支持 | 支持 | - | 支持 |
| **STM32G4** | Cortex-M4F | 支持 | 支持 | 支持 | 支持 | 支持 | - | 支持 |
| **STM32H5** | Cortex-M33 | 支持 | 支持 | 支持 | 支持 | 支持 | - | 支持 |
| **STM32H7** | Cortex-M7 | 支持 | 支持 | 支持 | 支持 | 支持 | - | 支持 |
| **STM32H7RS** | Cortex-M7 | 支持 | 支持 | 支持 | 支持 | 支持 | - | 支持 |

## 核心用法示例

### 1. 显式内存段放置宏（`<memory.hpp>`）

包含 `<BSP/bsp.hpp>` 后会自动引入当前芯片型号对应的 `memory.hpp`，宏名直接采用 `<MEMORY区域名>_<CODE|DATA|BSS|NOINIT>`。例如在 STM32H723 等多域总线芯片上，普通 `DMA1`/`DMA2` 无法访问默认的 `DTCMRAM`，可通过段宏将带初值或零初值缓冲显式放置到目标 SRAM 域：

```cpp
#include <array>
#include <cstdint>
#include "BSP/bsp.hpp"

// 放入 AXI SRAM（分别对应 .data.ram_d1 与 .bss.ram_d1）
RAM_D1_DATA std::array<std::uint8_t, 8> syncHeader{0xAA, 0x55, 0x01, 0x00};
RAM_D1_BSS  std::array<std::uint8_t, 1024> largeLogBuffer{};

// 放入 D2 SRAM（自动按 32 字节 D-Cache 行对齐，供 DMA1/DMA2 收发使用）
RAM_D2_DATA std::array<std::uint8_t, 32> uartDmaTxTemplate{0xFE, 0x01};
RAM_D2_BSS  std::array<std::uint8_t, 128> uartDmaRxBuffer{};

// 放入 D3 SRAM4（_DATA/_BSS 按 32 字节对齐供 BDMA 使用；_NOINIT 跨软复位保留）
RAM_D3_BSS    std::array<std::uint8_t, 64> lpuartBdmaRxBuffer{};
RAM_D3_NOINIT std::uint32_t rebootFaultCode;

// 放入 ITCMRAM 执行，复位时自动从 Flash 搬运，实现零等待取指
ITCMRAM_CODE float fastControlStep(float error) {
    return error * 12.5f;
}
```

### 2. 直接调用无 OS 裸后端接口

对于无需 `NomadOS` 后台队列/线程托管的简单阻塞收发或底层调试口，可直接通过 `PortTraits` 静态调用编译期内联的 `Backend`：

```cpp
#include <array>
#include <cstdint>
#include "BSP/bsp.hpp"

void sendDebugBanner() {
    using DebugUart = bsp::UartPortTraits<1>::Backend;
    static constexpr std::array<std::uint8_t, 7> msg{'R', 'E', 'A', 'D', 'Y', '\r', '\n'};
    (void)DebugUart::transmitBlocking(msg.data(), msg.size(), 10U);
}
```

## CubeMX 只读无侵入接入机制

开发者在 CubeMX 中只管配置硬件并直接点击 **Generate Code**，无需手改任何生成文件：

- **禁止混入原生 RTOS**：`cube.cmake` 在配置阶段检查 `.ioc`，若误开启 FreeRTOS / CMSIS-RTOS / ThreadX 会立即中断报错。
- **自动拆分初始化阶段**：`cube_split_main.cmake` 在构建目录内将 `main.c` 拆分为 `bsp::initCore()`（MPU、`HAL_Init`、时钟树）和 `bsp::initPeripherals()`（`MX_*_Init` 外设初始化），完整保留用户编写的 `USER CODE` 段，并自动剔除原生 `main.c` 与启动文件。
- **时基与句柄自动识别**：自动读取 `.ioc` 中的 `NVIC.TimeBaseIP`（TIMx 直通，共享 `SysTick` 时自动重命名桥接）；同时扫描生成源码中的顶层 HAL 句柄定义，导出平台中立的 `BSP_{UART,USRT,SPI,I2C,CAN,FDCAN}_AVAILABLE_MASK` 供上层自动接管。

## 板卡接入约定

新增板卡优先放置于业务工程 `App/board/<name>/`（或内置于本仓库 `board/<name>/`），只需提供一份声明式的 `board.cmake`：

```cmake
set(BSP_GENERATED_DIR "${CMAKE_CURRENT_LIST_DIR}/generated")
set(BSP_IOC_FILE "${BSP_GENERATED_DIR}/my_board.ioc")
set(BSP_PLATFORM ST)
set(BSP_SERIES H7)
set(BSP_DEVICE STM32H723)
set(BSP_MCU STM32H723VGT6)
set(BSP_DEVICE_STARTUP startup_stm32h723xx)
set(BSP_DEVICE_MEMORY_LAYOUT STM32H723XG_FLASH)
set(BSP_CPU_ARCHITECTURE arm)
set(BSP_CPU_CORE cortex-m7)
set(BSP_CPU_FPU fpv5-d16)
set(BSP_CPU_FLOAT_ABI hard)
set(BSP_CPU_CORES 1)
set(BSP_CPU_NVIC_PRIORITY_BITS 4)
```

启动文件、链接脚本与 `memory.hpp` 通过 `BSP_STARTUP_LINKER_SOURCE` 成套选择：

- **`FRAMEWORK`（默认）**：成套使用 `platform/<厂商>/series/<系列>/device/<BSP_DEVICE>/` 下的 `memory.hpp` 及 `<编译器族>/` 启动文件与链接脚本；
- **`BOARD`**：成套使用当前板卡目录（`App/board/<BSP_BOARD>` 优先于 `BSP/board/<BSP_BOARD>`）下可选的 `memory.hpp` 及 `<编译器族>/`（回退 `generated/`）启动文件与链接脚本。自定义链接脚本须保留 `NomadOS` 分阶段初始化表段（以 GNU `.ld` 为例，置于 `.rodata` 之后）：

```ld
  .nomados_init :
  {
    . = ALIGN(4);
    __nomados_init_start = .;
    KEEP(*(SORT_BY_NAME(.nomados_init.*)))
    __nomados_init_end = .;
    . = ALIGN(4);
  } >FLASH
```

## 作为子模块引入

本仓库在 [NomadFrame](https://github.com/NomadJoeviolet/NomadFrame) 工程根目录固定挂载于 `BSP/`，以保持全局 `#include "BSP/..."` 路径一致：

```bash
git submodule add -b main https://github.com/NomadJoeviolet/NomadBSP.git BSP
```
