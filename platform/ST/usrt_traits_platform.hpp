#pragma once

#include "BSP/platform/ST/common/usrt/usrt_backend.hpp"

#if BSP_ST_USRT_ENABLED

namespace bsp {

// USRT 实例按物理编号绑定到具备同步时钟能力的 USARTx；可用不代表已经生成句柄或初始化。
template<std::size_t LogicalId>
struct UsrtPortTraits {
    using Platform = platform::Stm32Hal;
    using Series = platform::st::detail::ActiveSeries;
    static constexpr Peripheral peripheral = Peripheral::Usrt;
    static constexpr std::size_t physical_id = LogicalId;
    using Backend = bsp::Backend<Platform, Series, peripheral, physical_id>;
};

} // namespace bsp

#endif // BSP_ST_USRT_ENABLED
