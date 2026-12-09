#pragma once

#include "BSP/platform/ST/common/hal_peripheral.hpp"

#if BSP_ST_I2C_ENABLED

#include "BSP/interface/peripheral/i2c/types.hpp"

namespace bsp::platform::st::detail {

// 规避 ST I2C v2 HAL 在 FIRST_FRAME 且 Size==256 时预装 1B 后误清 RELOAD 触发 ERROR_SIZE 的缺陷。
inline constexpr bool kI2cFirstFrame256Workaround = (SeriesTraits<ActiveSeries>::i2c == I2cArch::v2);

template<class Handle>
inline void readI2cSpeed([[maybe_unused]] const Handle& handle,
                         [[maybe_unused]] i2c::Config& out) noexcept {
    if constexpr (SeriesTraits<ActiveSeries>::i2c == I2cArch::v1) {
        if (handle.Init.ClockSpeed != 0U) {
            out.speed_source = i2c::SpeedSource::configured_nominal;
            out.nominal_bus_hz = handle.Init.ClockSpeed;
        }
    }
}

} // namespace bsp::platform::st::detail

#endif // BSP_ST_I2C_ENABLED
