#pragma once

#include "BSP/platform/ST/common/hal_peripheral.hpp"

#if BSP_ST_SPI_ENABLED

#include <cstddef>

// 仅声明当前型号具备的 SPI 句柄；未使用实例不产生链接依赖。
extern "C" {
#if defined(SPI1)
extern SPI_HandleTypeDef hspi1;
#endif
#if defined(SPI2)
extern SPI_HandleTypeDef hspi2;
#endif
#if defined(SPI3)
extern SPI_HandleTypeDef hspi3;
#endif
#if defined(SPI4)
extern SPI_HandleTypeDef hspi4;
#endif
#if defined(SPI5)
extern SPI_HandleTypeDef hspi5;
#endif
#if defined(SPI6)
extern SPI_HandleTypeDef hspi6;
#endif
}

namespace bsp::platform::st::detail {

constexpr bool isSpiInstance(std::size_t id) noexcept {
    switch (id) {
#if defined(SPI1)
    case 1: return true;
#endif
#if defined(SPI2)
    case 2: return true;
#endif
#if defined(SPI3)
    case 3: return true;
#endif
#if defined(SPI4)
    case 4: return true;
#endif
#if defined(SPI5)
    case 5: return true;
#endif
#if defined(SPI6)
    case 6: return true;
#endif
    default: return false;
    }
}

template<std::size_t Id>
SPI_HandleTypeDef& spiHandle() noexcept {
    static_assert(isSpiInstance(Id), "SPI instance is not available in this build");
#if defined(SPI1)
    if constexpr (Id == 1) return hspi1;
#endif
#if defined(SPI2)
    if constexpr (Id == 2) return hspi2;
#endif
#if defined(SPI3)
    if constexpr (Id == 3) return hspi3;
#endif
#if defined(SPI4)
    if constexpr (Id == 4) return hspi4;
#endif
#if defined(SPI5)
    if constexpr (Id == 5) return hspi5;
#endif
#if defined(SPI6)
    if constexpr (Id == 6) return hspi6;
#endif
}

} // namespace bsp::platform::st::detail

#endif // BSP_ST_SPI_ENABLED
