#pragma once

#include "BSP/platform/ST/common/hal_peripheral.hpp"

#if BSP_ST_I2C_ENABLED

#include "BSP/interface/peripheral/i2c/types.hpp"

namespace bsp::platform::st::detail {

// H5/H7RS 采用 I2C v2（TIMINGR）+ GPDMA（句柄 Mode 及单节点非循环链表检查）。
inline constexpr bool kI2cFirstFrame256Workaround = true;

inline void readI2cSpeed(const I2C_HandleTypeDef&, i2c::Config&) noexcept {}

#if BSP_ST_I2C_DMA_ENABLED
inline bool i2cDmaSupported(const DMA_HandleTypeDef* dma) noexcept {
    if (dma == nullptr) return false;
    if (dma->Mode == DMA_NORMAL) return true;
    if (dma->Mode != DMA_LINKEDLIST_NORMAL) return false;
    const auto* q = dma->LinkedListQueue;
    return q != nullptr && q->Head != nullptr && q->NodeNumber == 1U && q->FirstCircularNode == nullptr;
}
#endif

} // namespace bsp::platform::st::detail

#endif // BSP_ST_I2C_ENABLED
