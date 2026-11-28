#pragma once

#include "BSP/platform/ST/common/hal_peripheral.hpp"

#if BSP_ST_USRT_ENABLED

// 传统 Channel/Stream DMA 系列共用同一 USRT DMA 模式检查适配层。
#include "BSP/platform/ST/common/usrt/detail/usrt_dma_platform.hpp"

#endif // BSP_ST_USRT_ENABLED
