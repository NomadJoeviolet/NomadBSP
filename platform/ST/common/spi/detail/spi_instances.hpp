#pragma once

#include "BSP/platform/ST/common/hal_peripheral.hpp"

#if BSP_ST_SPI_ENABLED

#include <cstddef>

extern "C" {
extern SPI_HandleTypeDef hspi1, hspi2, hspi3, hspi4, hspi5, hspi6;
}

namespace bsp::platform::st::detail {

constexpr bool isSpiInstance(std::size_t id) noexcept {
#if defined(SPI1)
    if (id == 1) return true;
#endif
#if defined(SPI2)
    if (id == 2) return true;
#endif
#if defined(SPI3)
    if (id == 3) return true;
#endif
#if defined(SPI4)
    if (id == 4) return true;
#endif
#if defined(SPI5)
    if (id == 5) return true;
#endif
#if defined(SPI6)
    if (id == 6) return true;
#endif
    return false;
}

template<std::size_t Id>
SPI_HandleTypeDef& spiHandle() noexcept {
    static_assert(isSpiInstance(Id), "SPI instance is not available in this build");
    if constexpr (Id == 1) return hspi1;
    else if constexpr (Id == 2) return hspi2;
    else if constexpr (Id == 3) return hspi3;
    else if constexpr (Id == 4) return hspi4;
    else if constexpr (Id == 5) return hspi5;
    else return hspi6;
}

} // namespace bsp::platform::st::detail

#endif // BSP_ST_SPI_ENABLED
