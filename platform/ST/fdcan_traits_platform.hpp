#pragma once

#include "BSP/platform/ST/common/fdcan/fdcan_backend.hpp"

#if BSP_ST_FDCAN_ENABLED

namespace bsp {

// 默认逻辑编号等于物理编号；型号能力由 Backend 检查，句柄仍由板级提供。
template<std::size_t LogicalId>
struct FdcanPortTraits {
    using Platform = platform::Stm32Hal;
    using Series = platform::st::detail::ActiveSeries;
    static constexpr Peripheral peripheral = Peripheral::Fdcan;
    static constexpr std::size_t physical_id = LogicalId;
    using Backend = bsp::Backend<Platform, Series, peripheral, physical_id>;
};

} // namespace bsp

#endif // BSP_ST_FDCAN_ENABLED
