#pragma once

#include "BSP/platform/ST/common/hal_peripheral.hpp"

#if BSP_ST_USRT_ENABLED

#include <cstddef>

// 仅具备同步时钟能力的 USARTx 实例可通过 isUsrtInstance；未使用声明不产生链接依赖。
extern "C" {
extern USART_HandleTypeDef husart1, husart2, husart3, husart4, husart5, husart6,
                           husart7, husart8, husart9, husart10, husart11, husart12;
}

namespace bsp::platform::st::detail {

constexpr bool isUsrtInstance(std::size_t id) noexcept {
#if defined(USART1)
    if (id == 1) return true;
#endif
#if defined(USART2)
    if (id == 2) return true;
#endif
#if defined(USART3)
    if (id == 3) return true;
#endif
#if defined(USART4)
    if (id == 4) return true;
#endif
#if defined(USART5)
    if (id == 5) return true;
#endif
#if defined(USART6)
    if (id == 6) return true;
#endif
#if defined(USART7)
    if (id == 7) return true;
#endif
#if defined(USART8)
    if (id == 8) return true;
#endif
#if defined(USART9)
    if (id == 9) return true;
#endif
#if defined(USART10)
    if (id == 10) return true;
#endif
#if defined(USART11)
    if (id == 11) return true;
#endif
#if defined(USART12)
    if (id == 12) return true;
#endif
    return false;
}

template<std::size_t Id>
USART_HandleTypeDef& usrtHandle() noexcept {
    static_assert(isUsrtInstance(Id), "USRT synchronous instance is not available in this build");
    if constexpr (Id == 1) return husart1;
    else if constexpr (Id == 2) return husart2;
    else if constexpr (Id == 3) return husart3;
    else if constexpr (Id == 4) return husart4;
    else if constexpr (Id == 5) return husart5;
    else if constexpr (Id == 6) return husart6;
    else if constexpr (Id == 7) return husart7;
    else if constexpr (Id == 8) return husart8;
    else if constexpr (Id == 9) return husart9;
    else if constexpr (Id == 10) return husart10;
    else if constexpr (Id == 11) return husart11;
    else return husart12;
}

} // namespace bsp::platform::st::detail

#endif // BSP_ST_USRT_ENABLED
