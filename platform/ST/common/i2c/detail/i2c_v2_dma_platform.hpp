#pragma once

#include "BSP/platform/ST/common/hal_peripheral.hpp"

#if BSP_ST_I2C_ENABLED

#include "BSP/interface/peripheral/i2c/types.hpp"

namespace bsp::platform::st::detail {

// F0/F3/F7/G0/G4/H7 采用 I2C v2（TIMINGR）+ 传统 Channel/Stream DMA（及 H7 BDMA）。
// 规避 ST I2C v2 HAL 在 FIRST_FRAME 且 Size==256 时预装 1B 后误清 RELOAD 触发 ERROR_SIZE 的缺陷。
inline constexpr bool kI2cFirstFrame256Workaround = true;

inline void readI2cSpeed(const I2C_HandleTypeDef&, i2c::Config&) noexcept {}

#if BSP_ST_I2C_DMA_ENABLED
inline bool i2cDmaSupported(const DMA_HandleTypeDef* dma) noexcept {
    return dma != nullptr && dma->Init.Mode == DMA_NORMAL;
}
#endif

} // namespace bsp::platform::st::detail

#endif // BSP_ST_I2C_ENABLED
