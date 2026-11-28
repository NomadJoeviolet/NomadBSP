#pragma once

#include "BSP/platform/ST/common/hal_peripheral.hpp"

#if BSP_ST_USRT_DMA_ENABLED

namespace bsp::platform::st::detail {

// H5/H7RS 采用 GPDMA：有效模式存放在句柄 Mode，单次定长同步传输仅接纳普通模式或单节点非循环链表。
// DMA 请求、字节宽度、地址递增与缓冲区缓存维护由板级配置负责。
inline bool usrtDmaSupported(const DMA_HandleTypeDef* dma) noexcept {
    if (dma == nullptr) return false;
    if (dma->Mode == DMA_NORMAL) return true;
    if (dma->Mode != DMA_LINKEDLIST_NORMAL) return false;
    const auto* q = dma->LinkedListQueue;
    return q != nullptr && q->Head != nullptr && q->NodeNumber == 1U && q->FirstCircularNode == nullptr;
}

} // namespace bsp::platform::st::detail

#endif // BSP_ST_USRT_DMA_ENABLED
