#pragma once

#include "BSP/platform/ST/common/hal_peripheral.hpp"

#if BSP_ST_UART_DMA_ENABLED

namespace bsp::platform::st::detail {

// DMA 请求、字节宽度、地址递增与缓冲区缓存维护由板级配置负责。
// BSP 只检查传输模式，不创建、重配 DMA，也不改写链表或寄存器。
inline bool uartDmaSupported(const DMA_HandleTypeDef* dma, bool receive) noexcept {
    if (dma == nullptr) return false;
    return dma->Init.Mode == DMA_NORMAL || (receive && dma->Init.Mode == DMA_CIRCULAR);
}

} // namespace bsp::platform::st::detail

#endif // BSP_ST_UART_DMA_ENABLED
