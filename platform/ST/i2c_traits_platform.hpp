#pragma once

#include "BSP/platform/ST/common/i2c/i2c_backend.hpp"

#if BSP_ST_I2C_ENABLED

namespace bsp {

// I2C 实例按物理编号绑定；可用不代表已经生成句柄或初始化。
template<std::size_t LogicalId>
struct I2cPortTraits {
    using Platform = platform::Stm32Hal;
    using Series = platform::st::detail::ActiveSeries;
    static constexpr Peripheral peripheral = Peripheral::I2c;
    static constexpr std::size_t physical_id = LogicalId;
    using Backend = bsp::Backend<Platform, Series, peripheral, physical_id>;
};

} // namespace bsp

#endif // BSP_ST_I2C_ENABLED
