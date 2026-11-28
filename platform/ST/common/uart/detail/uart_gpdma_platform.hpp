#pragma once

#include "BSP/platform/ST/common/hal_peripheral.hpp"

#if BSP_ST_UART_DMA_ENABLED

namespace bsp::platform::st::detail {

// H5/H7RS 采用 GPDMA：有效模式存放在句柄 Mode，单节点链表可支持普通与循环接收。
// DMA 请求、字节宽度、地址递增与缓冲区缓存维护由板级配置负责。
inline bool uartDmaSupported(const DMA_HandleTypeDef* dma, bool receive) noexcept {
    if (dma == nullptr) return false;
    if (dma->Mode == DMA_NORMAL) return true;
    if (dma->Mode != DMA_LINKEDLIST_NORMAL && dma->Mode != DMA_LINKEDLIST_CIRCULAR) return false;
    const auto* queue = dma->LinkedListQueue;
    if (queue == nullptr || queue->Head == nullptr || queue->NodeNumber != 1U) return false;
    if (dma->Mode == DMA_LINKEDLIST_CIRCULAR) return receive && queue->FirstCircularNode == queue->Head;
    return queue->FirstCircularNode == nullptr;
}

} // namespace bsp::platform::st::detail

#endif // BSP_ST_UART_DMA_ENABLED
