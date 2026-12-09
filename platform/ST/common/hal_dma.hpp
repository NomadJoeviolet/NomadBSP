#pragma once

#include <cstddef>
#include "BSP/platform/ST/common/hal_peripheral.hpp"

#if defined(HAL_DMA_MODULE_ENABLED)

namespace bsp::platform::st::detail {

// DMA 请求、字节宽度、地址递增与缓冲区缓存维护由板级配置负责；
// BSP 只检查句柄传输模式，不创建、重配 DMA，也不改写链表或寄存器。
constexpr bool dmaNormalSupported(std::nullptr_t) noexcept { return false; }
constexpr bool dmaCircularSupported(std::nullptr_t) noexcept { return false; }

template<class DmaHandle>
constexpr bool dmaNormalSupported(const DmaHandle* dma) noexcept {
    if (dma == nullptr) return false;
    if constexpr (SeriesTraits<ActiveSeries>::dma == DmaArch::gpdma) {
#if defined(DMA_LINKEDLIST_NORMAL)
        if (dma->Mode == DMA_NORMAL) return true;
        if (dma->Mode != DMA_LINKEDLIST_NORMAL) return false;
        const auto* q = dma->LinkedListQueue;
        return q != nullptr && q->Head != nullptr && q->NodeNumber == 1U && q->FirstCircularNode == nullptr;
#else
        return false;
#endif
    } else {
        return dma->Init.Mode == DMA_NORMAL;
    }
}

template<class DmaHandle>
constexpr bool dmaCircularSupported(const DmaHandle* dma) noexcept {
    if (dma == nullptr) return false;
    if constexpr (SeriesTraits<ActiveSeries>::dma == DmaArch::gpdma) {
#if defined(DMA_LINKEDLIST_CIRCULAR)
        if (dma->Mode != DMA_LINKEDLIST_CIRCULAR) return false;
        const auto* q = dma->LinkedListQueue;
        return q != nullptr && q->Head != nullptr && q->NodeNumber == 1U && q->FirstCircularNode == q->Head;
#else
        return false;
#endif
    } else {
        return dma->Init.Mode == DMA_CIRCULAR;
    }
}

} // namespace bsp::platform::st::detail

#endif // defined(HAL_DMA_MODULE_ENABLED)
