#pragma once

#include "BSP/platform/ST/common/hal_peripheral.hpp"

#if BSP_ST_UART_ENABLED

#include <cstddef>

// 只声明当前型号存在的普通异步句柄；模板只引用实际使用的那个实例。
extern "C" {
#if defined(USART1) || defined(UART1)
extern UART_HandleTypeDef huart1;
#endif
#if defined(USART2) || defined(UART2)
extern UART_HandleTypeDef huart2;
#endif
#if defined(USART3) || defined(UART3)
extern UART_HandleTypeDef huart3;
#endif
#if defined(USART4) || defined(UART4)
extern UART_HandleTypeDef huart4;
#endif
#if defined(USART5) || defined(UART5)
extern UART_HandleTypeDef huart5;
#endif
#if defined(USART6) || defined(UART6)
extern UART_HandleTypeDef huart6;
#endif
#if defined(USART7) || defined(UART7)
extern UART_HandleTypeDef huart7;
#endif
#if defined(USART8) || defined(UART8)
extern UART_HandleTypeDef huart8;
#endif
#if defined(USART9) || defined(UART9)
extern UART_HandleTypeDef huart9;
#endif
#if defined(USART10) || defined(UART10)
extern UART_HandleTypeDef huart10;
#endif
#if defined(USART11) || defined(UART11)
extern UART_HandleTypeDef huart11;
#endif
#if defined(USART12) || defined(UART12)
extern UART_HandleTypeDef huart12;
#endif
}

namespace bsp::platform::st::detail {

constexpr bool isUartInstance(std::size_t id) noexcept {
    switch (id) {
#if defined(USART1) || defined(UART1)
    case 1: return true;
#endif
#if defined(USART2) || defined(UART2)
    case 2: return true;
#endif
#if defined(USART3) || defined(UART3)
    case 3: return true;
#endif
#if defined(USART4) || defined(UART4)
    case 4: return true;
#endif
#if defined(USART5) || defined(UART5)
    case 5: return true;
#endif
#if defined(USART6) || defined(UART6)
    case 6: return true;
#endif
#if defined(USART7) || defined(UART7)
    case 7: return true;
#endif
#if defined(USART8) || defined(UART8)
    case 8: return true;
#endif
#if defined(USART9) || defined(UART9)
    case 9: return true;
#endif
#if defined(USART10) || defined(UART10)
    case 10: return true;
#endif
#if defined(USART11) || defined(UART11)
    case 11: return true;
#endif
#if defined(USART12) || defined(UART12)
    case 12: return true;
#endif
    default: return false;
    }
}

template<std::size_t Id>
UART_HandleTypeDef& uartHandle() noexcept {
    static_assert(isUartInstance(Id), "UART instance is not available in this build");
#if defined(USART1) || defined(UART1)
    if constexpr (Id == 1) return huart1;
#endif
#if defined(USART2) || defined(UART2)
    if constexpr (Id == 2) return huart2;
#endif
#if defined(USART3) || defined(UART3)
    if constexpr (Id == 3) return huart3;
#endif
#if defined(USART4) || defined(UART4)
    if constexpr (Id == 4) return huart4;
#endif
#if defined(USART5) || defined(UART5)
    if constexpr (Id == 5) return huart5;
#endif
#if defined(USART6) || defined(UART6)
    if constexpr (Id == 6) return huart6;
#endif
#if defined(USART7) || defined(UART7)
    if constexpr (Id == 7) return huart7;
#endif
#if defined(USART8) || defined(UART8)
    if constexpr (Id == 8) return huart8;
#endif
#if defined(USART9) || defined(UART9)
    if constexpr (Id == 9) return huart9;
#endif
#if defined(USART10) || defined(UART10)
    if constexpr (Id == 10) return huart10;
#endif
#if defined(USART11) || defined(UART11)
    if constexpr (Id == 11) return huart11;
#endif
#if defined(USART12) || defined(UART12)
    if constexpr (Id == 12) return huart12;
#endif
}

} // namespace bsp::platform::st::detail

#endif // BSP_ST_UART_ENABLED

