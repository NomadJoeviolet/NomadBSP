# NomadBSP

`NomadFrame` 固件体系的板级支持与硬件抽象层（Board Support Package）。

本仓库对上层系统零代码依赖（不包含任何 `NomadOS` 头文件），通过 C++23 Concepts 与静态 `PortTraits` 向上层导出无虚函数开销的统一硬件后端接口，并提供 STM32 CubeMX 生成代码的只读无侵入构建接入。

## 目录结构

```text
NomadBSP/
├── board/                      # 内置标准参考板配置（如 dm_mc02_h723）
│   └── <board_name>/
│       ├── board.cmake         # 纯硬件事实声明（芯片、内核、FPU、启动/链接词干）
│       └── generated/          # CubeMX 原生生成目录（框架只读接入，不修改任何生成文件）
├── cmake/
│   ├── select_board.cmake      # 板卡优先级寻址（App/board/<name> 优先，回退至 BSP/board/<name>）与切板锁定
│   ├── toolchain/              # 编译器工具链定义与切换保护（gcc-arm-none-eabi，预留 armclang / iar-arm）
│   ├── linker.cmake            # 按编译器族解析芯片启动文件与链接脚本
│   ├── cube.cmake              # CubeMX 只读接入、RTOS 中间件拦截与 HAL 时基自动推导
│   └── cube_split_main.cmake   # 构建期从 Cube main.c 自动派生 bsp_init.c
├── interface/                  # 跨平台纯硬件接口契约（不依赖任何厂商 HAL 头）
│   ├── types.hpp               # 公共状态码 bsp::Status 与传输模式 bsp::TransferMode
│   ├── core/                   # CPU 原语（bsp::Cpu）、启动分段入口（initCore / initPeripherals）与编译器属性
│   └── peripheral/             # 外设后端 Concept 与逻辑端口 Traits（can / fdcan / uart / usrt / spi / i2c）
├── platform/                   # 芯片厂商平台实现
│   ├── ST/                     # STM32 全系列统一后端（覆盖 F0/F1/F2/F3/F4/F7/G0/G4/H5/H7/H7RS）
│   │   ├── common/             # 跨系列复用的 CPU 与通信外设 HAL 后端实现
│   │   └── series/             # 系列 HAL 适配、型号内存分段宏（memory.hpp）及启动/链接脚本
│   └── TI/                     # TI 平台扩展预留目录
├── bsp.hpp                     # BSP 公共接口汇总头
└── CMakeLists.txt              # 平台路由构建入口
```

## 核心设计

### 1. 接口与平台正交解耦
- `interface/` 仅使用标准 C++23 定义各外设的配置结构体、事件枚举与 `Backend` Concept（例如 `UartConfigurationBackend`、`UartInterruptBackend`、`UartDmaBackend`），各外设目录横向完全独立、互不交叉包含。
- 上层或裸调代码通过 `bsp::<Periph>PortTraits<LogicalId>::Backend` 静态绑定具体物理外设，所有接口调用在编译期直接内联，无运行时多态开销。

### 2. CubeMX 只读无侵入接入
开发者在 CubeMX 中只负责配置引脚、时钟、DMA 与中断优先级并直接点击 **Generate Code**，无需手动删改生成物：
- **禁止原生 RTOS 混入**：`cube.cmake` 在配置期扫描 `.ioc`，若误勾选 FreeRTOS / CMSIS-RTOS / ThreadX 会立即报错拦截，保证内核唯一归属 `NomadOS`。
- **自动拆分初始化阶段**：`cube_split_main.cmake` 在 `build/` 目录内将 Cube 生成的 `main.c` 拆分为 `bsp::initCore()`（MPU、`HAL_Init`、系统时钟）和 `bsp::initPeripherals()`（`MX_*_Init` 外设段），原样保留所有 `USER CODE` 段，同时剔除 Cube 自带的 `main.c` 与启动文件。
- **时基自动适配**：自动读取 `.ioc` 中的 `NVIC.TimeBaseIP`；若使用 TIMx 则零额外开销直通，若与 RTOS 共享 `SysTick` 则自动启用中断重命名桥接。
- **已生成外设自动导出**：`cube.cmake` 自动扫描生成源码中的顶层 HAL 句柄定义（剔除注释与 `extern` 声明），导出平台中立的 `BSP_<PERIPH>_AVAILABLE_MASK`（`UART` / `USRT` / `SPI` / `I2C` / `CAN` / `FDCAN`），供 `NomadOS` 零配置自动开放对应受管端口。

### 3. 确定性内存布局与段放置宏
芯片设备目录（如 `platform/ST/series/H7/device/STM32H723/`）提供接管后的启动文件、链接脚本与 `<memory.hpp>`：
- 移除 `Reset_Handler` 中过早执行的 `__libc_init_array`，交由 `NomadOS` 在调度器与硬件就绪后统一执行一次全局 C++ 构造。
- 提供显式内存段宏（以 STM32H723 为例：`BSP_ITCMRAM_CODE`、`BSP_DTCMRAM_DATA`、`BSP_RAM_D1_BSS`、`BSP_RAM_D2_BSS`、`BSP_RAM_D3_NOINIT`），方便将 DMA 缓冲区精确放置到非 DTCM 区域。

## 板卡接入约定

新增板卡（优先置于业务工程 `App/board/<name>/`，或内置于本仓 `board/<name>/`）只需提供一份纯声明式的 `board.cmake`：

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

## 在 NomadFrame 中作为子模块挂载

本仓库在顶层工程中固定挂载于根目录 `BSP/` 下，以保持全局 `#include "BSP/..."` 路径一致：

```powershell
git submodule add -b main https://github.com/NomadJoeviolet/NomadBSP.git BSP
```
