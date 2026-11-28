#pragma once

#include "BSP/platform/ST/common/hal_peripheral.hpp"

#if BSP_ST_I2C_ENABLED

#include "BSP/interface/peripheral/i2c/types.hpp"

namespace bsp::platform::st::detail {

// F1/F2/F4 采用 I2C v1（CCR/TRISE）：直接从 Init.ClockSpeed 读取标称速率，无 256B RELOAD 缺陷。
inline constexpr bool kI2cFirstFrame256Workaround = false;

inline void readI2cSpeed(const I2C_HandleTypeDef& handle, i2c::Config& out) noexcept {
    if (handle.Init.ClockSpeed != 0U) {
        out.speed_source = i2c::SpeedSource::configured_nominal;
        out.nominal_bus_hz = handle.Init.ClockSpeed;
    }
}

#if BSP_ST_I2C_DMA_ENABLED
inline bool i2cDmaSupported(const DMA_HandleTypeDef* dma) noexcept {
    return dma != nullptr && dma->Init.Mode == DMA_NORMAL;
}
#endif

} // namespace bsp::platform::st::detail

#endif // BSP_ST_I2C_ENABLED
