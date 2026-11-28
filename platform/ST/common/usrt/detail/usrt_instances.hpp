#pragma once

#include "BSP/platform/ST/common/hal_peripheral.hpp"

#if BSP_ST_USRT_ENABLED

#include <cstddef>

// 只声明具备同步时钟能力的 USARTx 句柄（husart1..12），排除纯异步 UARTx；模板只引用实际使用的实例。
extern "C" {
#if defined(USART1)
extern USART_HandleTypeDef husart1;
#endif
#if defined(USART2)
extern USART_HandleTypeDef husart2;
#endif
#if defined(USART3)
extern USART_HandleTypeDef husart3;
#endif
#if defined(USART4)
extern USART_HandleTypeDef husart4;
#endif
#if defined(USART5)
extern USART_HandleTypeDef husart5;
#endif
#if defined(USART6)
extern USART_HandleTypeDef husart6;
#endif
#if defined(USART7)
extern USART_HandleTypeDef husart7;
#endif
#if defined(USART8)
extern USART_HandleTypeDef husart8;
#endif
#if defined(USART9)
extern USART_HandleTypeDef husart9;
#endif
#if defined(USART10)
extern USART_HandleTypeDef husart10;
#endif
#if defined(USART11)
extern USART_HandleTypeDef husart11;
#endif
#if defined(USART12)
extern USART_HandleTypeDef husart12;
#endif
}

namespace bsp::platform::st::detail {

constexpr bool isUsrtInstance(std::size_t id) noexcept {
    switch (id) {
#if defined(USART1)
    case 1: return true;
#endif
#if defined(USART2)
    case 2: return true;
#endif
#if defined(USART3)
    case 3: return true;
#endif
#if defined(USART4)
    case 4: return true;
#endif
#if defined(USART5)
    case 5: return true;
#endif
#if defined(USART6)
    case 6: return true;
#endif
#if defined(USART7)
    case 7: return true;
#endif
#if defined(USART8)
    case 8: return true;
#endif
#if defined(USART9)
    case 9: return true;
#endif
#if defined(USART10)
    case 10: return true;
#endif
#if defined(USART11)
    case 11: return true;
#endif
#if defined(USART12)
    case 12: return true;
#endif
    default: return false;
    }
}

template<std::size_t Id>
USART_HandleTypeDef& usrtHandle() noexcept {
    static_assert(isUsrtInstance(Id), "USRT synchronous instance is not available in this build");
#if defined(USART1)
    if constexpr (Id == 1) return husart1;
#endif
#if defined(USART2)
    if constexpr (Id == 2) return husart2;
#endif
#if defined(USART3)
    if constexpr (Id == 3) return husart3;
#endif
#if defined(USART4)
    if constexpr (Id == 4) return husart4;
#endif
#if defined(USART5)
    if constexpr (Id == 5) return husart5;
#endif
#if defined(USART6)
    if constexpr (Id == 6) return husart6;
#endif
#if defined(USART7)
    if constexpr (Id == 7) return husart7;
#endif
#if defined(USART8)
    if constexpr (Id == 8) return husart8;
#endif
#if defined(USART9)
    if constexpr (Id == 9) return husart9;
#endif
#if defined(USART10)
    if constexpr (Id == 10) return husart10;
#endif
#if defined(USART11)
    if constexpr (Id == 11) return husart11;
#endif
#if defined(USART12)
    if constexpr (Id == 12) return husart12;
#endif
}

} // namespace bsp::platform::st::detail

#endif // BSP_ST_USRT_ENABLED
