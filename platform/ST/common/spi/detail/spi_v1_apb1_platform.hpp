#pragma once

#include "BSP/platform/ST/common/hal_peripheral.hpp"

#if BSP_ST_SPI_ENABLED

#include <cstddef>
#include <cstdint>
#include "BSP/interface/peripheral/spi/types.hpp"

namespace bsp::platform::st::detail {

// F0/G0 采用传统 SPI v1/v2 + 单 APB 总线（全部 SPI 实例挂接 PCLK1）+ 传统 Channel DMA。
inline constexpr bool kSpiAutonomousRxDma = false;

inline std::uint32_t spiClockHz(const SPI_TypeDef*) noexcept {
#if defined(HAL_RCC_MODULE_ENABLED)
    return HAL_RCC_GetPCLK1Freq();
#else
    return 0u;
#endif
}

inline std::size_t spiMaxFrames(const SPI_HandleTypeDef&, bool, spi::FrameSize) noexcept {
    return 65535u;
}

#if BSP_ST_SPI_DMA_ENABLED
inline bool spiDmaSupported(const DMA_HandleTypeDef* dma) noexcept {
    return dma != nullptr && dma->Init.Mode == DMA_NORMAL;
}
#endif

} // namespace bsp::platform::st::detail

#endif // BSP_ST_SPI_ENABLED
