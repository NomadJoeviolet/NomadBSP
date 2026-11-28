#pragma once

#include "BSP/platform/ST/common/hal_peripheral.hpp"

#if BSP_ST_USRT_DMA_ENABLED

namespace bsp::platform::st::detail {

// 传统 Channel/Stream DMA 系列单次定长同步传输仅接纳 DMA_NORMAL；
// DMA 请求、字节宽度、地址递增与缓冲区缓存维护由板级配置负责。
inline bool usrtDmaSupported(const DMA_HandleTypeDef* dma) noexcept {
    return dma != nullptr && dma->Init.Mode == DMA_NORMAL;
}

} // namespace bsp::platform::st::detail

#endif // BSP_ST_USRT_DMA_ENABLED
