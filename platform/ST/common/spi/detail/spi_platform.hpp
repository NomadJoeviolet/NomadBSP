#pragma once

#include "BSP/platform/ST/common/hal_peripheral.hpp"

#if BSP_ST_SPI_ENABLED

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include "BSP/interface/peripheral/spi/types.hpp"

namespace bsp::platform::st::detail {

inline constexpr bool kSpiAutonomousRxDma = (SeriesTraits<ActiveSeries>::spi == SpiArch::v3);

inline std::uint32_t spiClockHz([[maybe_unused]] const SPI_TypeDef* inst) noexcept {
#if defined(HAL_RCC_MODULE_ENABLED)
    if constexpr (SeriesTraits<ActiveSeries>::spi == SpiArch::v1_apb1) {
        return HAL_RCC_GetPCLK1Freq();
    } else if constexpr (SeriesTraits<ActiveSeries>::spi == SpiArch::v1_apb12) {
#if !defined(__STM32F0xx_HAL_H) && !defined(__STM32G0xx_HAL_H)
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
    } else {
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
        return 0u;
    }
#else
    return 0u;
#endif
}

inline std::size_t spiMaxFrames([[maybe_unused]] const SPI_HandleTypeDef& h,
                                [[maybe_unused]] bool use_dma,
                                [[maybe_unused]] spi::FrameSize fs) noexcept {
    if constexpr (SeriesTraits<ActiveSeries>::spi == SpiArch::v3) {
        std::size_t limit = 65535u;
#if defined(IS_SPI_LIMITED_INSTANCE)
        if (IS_SPI_LIMITED_INSTANCE(h.Instance)) limit = 1023u;
#endif
        if constexpr (SeriesTraits<ActiveSeries>::dma == DmaArch::gpdma) {
            if (use_dma && fs == spi::FrameSize::sixteen_bit) {
                limit = std::min<std::size_t>(limit, 32767u);
            }
        }
        return limit;
    } else {
        return 65535u;
    }
}

} // namespace bsp::platform::st::detail

#endif // BSP_ST_SPI_ENABLED
