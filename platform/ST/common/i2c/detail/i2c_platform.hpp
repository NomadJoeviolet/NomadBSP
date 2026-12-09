#pragma once

#include "BSP/platform/ST/common/hal_peripheral.hpp"

#if BSP_ST_I2C_ENABLED

#include <cstdint>

namespace bsp::platform::st::detail {

// 规避 ST I2C v2 HAL 在 FIRST_FRAME 且 Size==256 时预装 1B 后误清 RELOAD 触发 ERROR_SIZE 的缺陷。
inline constexpr bool kI2cFirstFrame256Workaround = (SeriesTraits<ActiveSeries>::i2c == I2cArch::v2);

template <class Handle>
inline std::uint32_t readI2cClockHz([[maybe_unused]] const Handle& handle) noexcept {
    if constexpr (SeriesTraits<ActiveSeries>::i2c == I2cArch::v1) {
        return handle.Init.ClockSpeed;
    } else {
        return 0U;
    }
}

template <class Handle>
inline bool applyI2cClockHz([[maybe_unused]] Handle& handle, std::uint32_t clock_hz) noexcept {
    if (clock_hz == 0U) return true;
    if constexpr (SeriesTraits<ActiveSeries>::i2c == I2cArch::v1) {
        if (clock_hz > 400000U) return false;
        handle.Init.ClockSpeed = clock_hz;
        return true;
    } else {
        return false;
    }
}

} // namespace bsp::platform::st::detail

#endif // BSP_ST_I2C_ENABLED
