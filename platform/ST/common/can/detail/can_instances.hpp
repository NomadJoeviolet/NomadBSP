#pragma once

#include "BSP/platform/ST/common/hal_peripheral.hpp"

#if BSP_ST_CAN_ENABLED

#include <concepts>
#include <cstddef>

// 只声明工程提供的句柄。单实例工程存在 hcan/hcan1 两种命名，下面的模板只引用
// 当前系列约定的名称；其余声明不创建对象，也不会产生链接依赖。
extern "C" {
#if defined(CAN) || defined(CAN1)
extern CAN_HandleTypeDef hcan;
extern CAN_HandleTypeDef hcan1;
#endif
#if defined(CAN2)
extern CAN_HandleTypeDef hcan2;
#endif
#if defined(CAN3)
extern CAN_HandleTypeDef hcan3;
#endif
}

namespace bsp::platform::st::detail {

constexpr bool isCanInstance(std::size_t id) noexcept {
    switch (id) {
#if defined(CAN) || defined(CAN1)
    case 1: return true;
#endif
#if defined(CAN2)
    case 2: return true;
#endif
#if defined(CAN3)
    case 3: return true;
#endif
    default: return false;
    }
}

template<std::size_t Id>
CAN_HandleTypeDef& canHandle() noexcept {
    static_assert(isCanInstance(Id), "CAN instance is not available in this build");
    if constexpr (Id == 1) {
#if !defined(CAN2)
        if constexpr (std::same_as<ActiveSeries, series::F0> ||
                      std::same_as<ActiveSeries, series::F1> ||
                      std::same_as<ActiveSeries, series::F3>) return hcan;
        else
#endif
            return hcan1;
    }
#if defined(CAN2)
    if constexpr (Id == 2) return hcan2;
#endif
#if defined(CAN3)
    if constexpr (Id == 3) return hcan3;
#endif
}

} // namespace bsp::platform::st::detail

#endif // BSP_ST_CAN_ENABLED
