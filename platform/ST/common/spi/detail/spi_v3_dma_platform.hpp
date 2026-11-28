#pragma once

#include "BSP/platform/ST/common/hal_peripheral.hpp"

#if BSP_ST_SPI_ENABLED

#include <cstddef>
#include <cstdint>
#include "BSP/interface/peripheral/spi/types.hpp"

namespace bsp::platform::st::detail {

// H7 采用新架构 SPI v3（TSIZE/CSTART 自发主机接收时钟，SPI6 受限 1023 帧）+ 独立多路复用内核时钟 + 传统 DMA。
inline constexpr bool kSpiAutonomousRxDma = true;

inline std::uint32_t spiClockHz([[maybe_unused]] const SPI_TypeDef* inst) noexcept {
#if defined(HAL_RCC_MODULE_ENABLED)
#if defined(SPI1) && defined(RCC_PERIPHCLK_SPI1)
    if (inst == SPI1) return HAL_RCCEx_GetPeriphCLKFreq(RCC_PERIPHCLK_SPI1);
#endif
#if defined(SPI2) && defined(RCC_PERIPHCLK_SPI2)
    if (inst == SPI2) return HAL_RCCEx_GetPeriphCLKFreq(RCC_PERIPHCLK_SPI2);
#endif
#if defined(SPI3) && defined(RCC_PERIPHCLK_SPI3)
    if (inst == SPI3) return HAL_RCCEx_GetPeriphCLKFreq(RCC_PERIPHCLK_SPI3);
#endif
#if defined(SPI4) && defined(RCC_PERIPHCLK_SPI4)
    if (inst == SPI4) return HAL_RCCEx_GetPeriphCLKFreq(RCC_PERIPHCLK_SPI4);
#endif
#if defined(SPI5) && defined(RCC_PERIPHCLK_SPI5)
    if (inst == SPI5) return HAL_RCCEx_GetPeriphCLKFreq(RCC_PERIPHCLK_SPI5);
#endif
#if defined(SPI6) && defined(RCC_PERIPHCLK_SPI6)
    if (inst == SPI6) return HAL_RCCEx_GetPeriphCLKFreq(RCC_PERIPHCLK_SPI6);
#endif
#endif
    return 0u;
}

inline std::size_t spiMaxFrames(const SPI_HandleTypeDef& h, bool, spi::FrameSize) noexcept {
#if defined(IS_SPI_LIMITED_INSTANCE)
    if (IS_SPI_LIMITED_INSTANCE(h.Instance)) return 1023u;
#else
    (void)h;
#endif
    return 65535u;
}

#if BSP_ST_SPI_DMA_ENABLED
inline bool spiDmaSupported(const DMA_HandleTypeDef* dma) noexcept {
    return dma != nullptr && dma->Init.Mode == DMA_NORMAL;
}
#endif

} // namespace bsp::platform::st::detail

#endif // BSP_ST_SPI_ENABLED
