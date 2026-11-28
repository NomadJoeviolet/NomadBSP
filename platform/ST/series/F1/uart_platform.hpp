#pragma once

#include "BSP/platform/ST/common/hal_peripheral.hpp"

#if BSP_ST_UART_ENABLED

// 传统 Channel/Stream DMA 系列共用同一 UART DMA 模式检查适配层。
#include "BSP/platform/ST/common/uart/detail/uart_dma_platform.hpp"

#endif // BSP_ST_UART_ENABLED
