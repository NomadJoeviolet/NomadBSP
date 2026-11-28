#pragma once

#include "BSP/platform/ST/common/hal_peripheral.hpp"

#if BSP_ST_SPI_ENABLED

#include <cstddef>
#include <cstdint>
#include "BSP/interface/peripheral/spi/types.hpp"

namespace bsp::platform::st::detail {

// F1/F2/F3/F4/F7/G4 采用传统 SPI v1/v2 + 双 APB 总线（SPI2/3 挂 PCLK1，其余挂 PCLK2）+ 传统 DMA。
inline constexpr bool kSpiAutonomousRxDma = false;

inline std::uint32_t spiClockHz([[maybe_unused]] const SPI_TypeDef* inst) noexcept {
#if defined(HAL_RCC_MODULE_ENABLED)
#if defined(SPI2)
    if (inst == SPI2) return HAL_RCC_GetPCLK1Freq();
#endif
#if defined(SPI3)
    if (inst == SPI3) return HAL_RCC_GetPCLK1Freq();
#endif
    return HAL_RCC_GetPCLK2Freq();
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
