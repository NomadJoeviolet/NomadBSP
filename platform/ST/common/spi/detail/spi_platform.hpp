#pragma once

#include "BSP/platform/ST/common/hal_peripheral.hpp"

#if BSP_ST_SPI_ENABLED

#include <algorithm>
#include <cstddef>
#include "BSP/interface/peripheral/spi/types.hpp"

namespace bsp::platform::st::detail {

inline constexpr bool kSpiAutonomousRxDma = (SeriesTraits<ActiveSeries>::spi == SpiArch::v3);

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
