#pragma once

#include "BSP/platform/ST/common/hal_peripheral.hpp"

#if BSP_ST_FDCAN_ENABLED

#include <cstddef>

// 仅声明型号实际具备的实例，句柄的定义与初始化仍由工程提供。
// 未使用的声明不产生链接依赖；这里不创建句柄或句柄地址表。
extern "C" {
#if defined(FDCAN1)
extern FDCAN_HandleTypeDef hfdcan1;
#endif
#if defined(FDCAN2)
extern FDCAN_HandleTypeDef hfdcan2;
#endif
#if defined(FDCAN3)
extern FDCAN_HandleTypeDef hfdcan3;
#endif
}

namespace bsp::platform::st::detail {

// 同一系列的型号可能有不同数量的控制器，以 CMSIS 设备头为准。
constexpr bool isFdcanInstance(std::size_t id) noexcept {
    switch (id) {
#if defined(FDCAN1)
    case 1: return true;
#endif
#if defined(FDCAN2)
    case 2: return true;
#endif
#if defined(FDCAN3)
    case 3: return true;
#endif
    default: return false;
    }
}

// Backend 已在类定义处检查编号；模板只引用被选中实例的句柄。
template<std::size_t Id>
FDCAN_HandleTypeDef& fdcanHandle() noexcept {
    static_assert(isFdcanInstance(Id), "FDCAN instance is not available in this build");
#if defined(FDCAN1)
    if constexpr (Id == 1) return hfdcan1;
#endif
#if defined(FDCAN2)
    if constexpr (Id == 2) return hfdcan2;
#endif
#if defined(FDCAN3)
    if constexpr (Id == 3) return hfdcan3;
#endif
}

} // namespace bsp::platform::st::detail

#endif // BSP_ST_FDCAN_ENABLED
