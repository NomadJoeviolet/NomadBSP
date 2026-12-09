#pragma once

#include "BSP/platform/ST/common/hal_peripheral.hpp"

#if BSP_ST_I2C_ENABLED

#include <cstddef>

extern "C" {
extern I2C_HandleTypeDef hi2c1, hi2c2, hi2c3, hi2c4, hi2c5, hi2c6;
}

namespace bsp::platform::st::detail {

constexpr bool isI2cInstance(std::size_t id) noexcept {
#if defined(I2C1)
    if (id == 1) return true;
#endif
#if defined(I2C2)
    if (id == 2) return true;
#endif
#if defined(I2C3)
    if (id == 3) return true;
#endif
#if defined(I2C4)
    if (id == 4) return true;
#endif
#if defined(I2C5)
    if (id == 5) return true;
#endif
#if defined(I2C6)
    if (id == 6) return true;
#endif
    return false;
}

template<std::size_t Id>
I2C_HandleTypeDef& i2cHandle() noexcept {
    static_assert(isI2cInstance(Id), "I2C instance is not available in this build");
    if constexpr (Id == 1) return hi2c1;
    else if constexpr (Id == 2) return hi2c2;
    else if constexpr (Id == 3) return hi2c3;
    else if constexpr (Id == 4) return hi2c4;
    else if constexpr (Id == 5) return hi2c5;
    else return hi2c6;
}

} // namespace bsp::platform::st::detail

#endif // BSP_ST_I2C_ENABLED
