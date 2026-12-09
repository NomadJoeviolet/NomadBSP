#pragma once

#include "BSP/platform/ST/common/hal_peripheral.hpp"

#if BSP_ST_UART_ENABLED

#include <cstddef>

// 外部句柄声明不分配存储；模板只实例化并链接被选中实例的句柄符号。
extern "C" {
extern UART_HandleTypeDef huart1, huart2, huart3, huart4, huart5, huart6,
                          huart7, huart8, huart9, huart10, huart11, huart12;
}

namespace bsp::platform::st::detail {

constexpr bool isUartInstance(std::size_t id) noexcept {
#if defined(USART1) || defined(UART1)
    if (id == 1) return true;
#endif
#if defined(USART2) || defined(UART2)
    if (id == 2) return true;
#endif
#if defined(USART3) || defined(UART3)
    if (id == 3) return true;
#endif
#if defined(USART4) || defined(UART4)
    if (id == 4) return true;
#endif
#if defined(USART5) || defined(UART5)
    if (id == 5) return true;
#endif
#if defined(USART6) || defined(UART6)
    if (id == 6) return true;
#endif
#if defined(USART7) || defined(UART7)
    if (id == 7) return true;
#endif
#if defined(USART8) || defined(UART8)
    if (id == 8) return true;
#endif
#if defined(USART9) || defined(UART9)
    if (id == 9) return true;
#endif
#if defined(USART10) || defined(UART10)
    if (id == 10) return true;
#endif
#if defined(USART11) || defined(UART11)
    if (id == 11) return true;
#endif
#if defined(USART12) || defined(UART12)
    if (id == 12) return true;
#endif
    return false;
}

template<std::size_t Id>
UART_HandleTypeDef& uartHandle() noexcept {
    static_assert(isUartInstance(Id), "UART instance is not available in this build");
    if constexpr (Id == 1) return huart1;
    else if constexpr (Id == 2) return huart2;
    else if constexpr (Id == 3) return huart3;
    else if constexpr (Id == 4) return huart4;
    else if constexpr (Id == 5) return huart5;
    else if constexpr (Id == 6) return huart6;
    else if constexpr (Id == 7) return huart7;
    else if constexpr (Id == 8) return huart8;
    else if constexpr (Id == 9) return huart9;
    else if constexpr (Id == 10) return huart10;
    else if constexpr (Id == 11) return huart11;
    else return huart12;
}

} // namespace bsp::platform::st::detail

#endif // BSP_ST_UART_ENABLED
