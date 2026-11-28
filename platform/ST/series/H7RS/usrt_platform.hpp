#pragma once

#include "BSP/platform/ST/common/hal_peripheral.hpp"

#if BSP_ST_USRT_ENABLED

// H5/H7RS GPDMA 系列共用链表型 USRT DMA 模式检查适配层。
#include "BSP/platform/ST/common/usrt/detail/usrt_gpdma_platform.hpp"

#endif // BSP_ST_USRT_ENABLED
