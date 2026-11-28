#pragma once

#include "BSP/platform/ST/common/hal_peripheral.hpp"

#if BSP_ST_I2C_ENABLED

#include <cstddef>

// 仅声明当前型号具备的 I2C 句柄；未使用实例不产生链接依赖。
extern "C" {
#if defined(I2C1)
extern I2C_HandleTypeDef hi2c1;
#endif
#if defined(I2C2)
extern I2C_HandleTypeDef hi2c2;
#endif
#if defined(I2C3)
extern I2C_HandleTypeDef hi2c3;
#endif
#if defined(I2C4)
extern I2C_HandleTypeDef hi2c4;
#endif
#if defined(I2C5)
extern I2C_HandleTypeDef hi2c5;
#endif
#if defined(I2C6)
extern I2C_HandleTypeDef hi2c6;
#endif
}

namespace bsp::platform::st::detail {

constexpr bool isI2cInstance(std::size_t id) noexcept {
    switch (id) {
#if defined(I2C1)
    case 1: return true;
#endif
#if defined(I2C2)
    case 2: return true;
#endif
#if defined(I2C3)
    case 3: return true;
#endif
#if defined(I2C4)
    case 4: return true;
#endif
#if defined(I2C5)
    case 5: return true;
#endif
#if defined(I2C6)
    case 6: return true;
#endif
    default: return false;
    }
}

template<std::size_t Id>
I2C_HandleTypeDef& i2cHandle() noexcept {
    static_assert(isI2cInstance(Id), "I2C instance is not available in this build");
#if defined(I2C1)
    if constexpr (Id == 1) return hi2c1;
#endif
#if defined(I2C2)
    if constexpr (Id == 2) return hi2c2;
#endif
#if defined(I2C3)
    if constexpr (Id == 3) return hi2c3;
#endif
#if defined(I2C4)
    if constexpr (Id == 4) return hi2c4;
#endif
#if defined(I2C5)
    if constexpr (Id == 5) return hi2c5;
#endif
#if defined(I2C6)
    if constexpr (Id == 6) return hi2c6;
#endif
}

} // namespace bsp::platform::st::detail

#endif // BSP_ST_I2C_ENABLED
