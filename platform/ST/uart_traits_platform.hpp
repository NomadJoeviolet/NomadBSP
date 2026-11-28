#pragma once

#include "BSP/platform/ST/common/uart/uart_backend.hpp"

#if BSP_ST_UART_ENABLED

namespace bsp {

// UART/USART 的异步实例按物理编号绑定；可用不代表已经生成句柄或初始化。
template<std::size_t LogicalId>
struct UartPortTraits {
    using Platform = platform::Stm32Hal;
    using Series = platform::st::detail::ActiveSeries;
    static constexpr Peripheral peripheral = Peripheral::Uart;
    static constexpr std::size_t physical_id = LogicalId;
    using Backend = bsp::Backend<Platform, Series, peripheral, physical_id>;
};

} // namespace bsp

#endif // BSP_ST_UART_ENABLED
