#pragma once

#include "BSP/platform/ST/common/hal_peripheral.hpp"

#if BSP_ST_FDCAN_ENABLED

#include <cstddef>

extern "C" {
extern FDCAN_HandleTypeDef hfdcan1, hfdcan2, hfdcan3;
}

namespace bsp::platform::st::detail {

constexpr bool isFdcanInstance(std::size_t id) noexcept {
#if defined(FDCAN1)
    if (id == 1) return true;
#endif
#if defined(FDCAN2)
    if (id == 2) return true;
#endif
#if defined(FDCAN3)
    if (id == 3) return true;
#endif
    return false;
}

template<std::size_t Id>
FDCAN_HandleTypeDef& fdcanHandle() noexcept {
    static_assert(isFdcanInstance(Id), "FDCAN instance is not available in this build");
    if constexpr (Id == 1) return hfdcan1;
    else if constexpr (Id == 2) return hfdcan2;
    else return hfdcan3;
}

} // namespace bsp::platform::st::detail

#endif // BSP_ST_FDCAN_ENABLED
