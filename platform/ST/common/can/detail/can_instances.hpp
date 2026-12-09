#pragma once

#include "BSP/platform/ST/common/hal_peripheral.hpp"

#if BSP_ST_CAN_ENABLED

#include <concepts>
#include <cstddef>

// 单实例工程存在 hcan/hcan1 两种命名；未使用声明不产生链接依赖。
extern "C" {
extern CAN_HandleTypeDef hcan, hcan1, hcan2, hcan3;
}

namespace bsp::platform::st::detail {

constexpr bool isCanInstance(std::size_t id) noexcept {
#if defined(CAN) || defined(CAN1)
    if (id == 1) return true;
#endif
#if defined(CAN2)
    if (id == 2) return true;
#endif
#if defined(CAN3)
    if (id == 3) return true;
#endif
    return false;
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
    } else if constexpr (Id == 2) return hcan2;
    else return hcan3;
}

} // namespace bsp::platform::st::detail

#endif // BSP_ST_CAN_ENABLED
