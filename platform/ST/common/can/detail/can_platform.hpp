#pragma once

#include "BSP/platform/ST/common/hal_peripheral.hpp"

#if BSP_ST_CAN_ENABLED

#include <cstdint>
#include "BSP/interface/peripheral/can/types.hpp"

namespace bsp::platform::st::detail {

struct CanFilterBanks {
    CAN_TypeDef* registers;
    std::uint32_t first;
    std::uint32_t count;
    std::uint32_t slave_start;
};

inline CanFilterBanks canFilterBanks(const CAN_HandleTypeDef& handle) noexcept {
#if defined(CAN3)
    if (handle.Instance == CAN3) return {CAN3, 0, 14, 0};
#endif
#if defined(CAN2)
    // CAN1/CAN2 共用 CAN1 的过滤器。只支持通常的双实例分配，不推断全分配特殊模式。
    const std::uint32_t split = (CAN1->FMR & CAN_FMR_CAN2SB) >> CAN_FMR_CAN2SB_Pos;
    if (split == 0 || split > 27U) return {CAN1, 0, 0, split};
    if (handle.Instance == CAN2) return {CAN1, split, 28U - split, split};
    return {CAN1, 0, split, split};
#else
    return {handle.Instance, 0, 14, 0};
#endif
}

// 两个接收 FIFO 各有三个槽位，容量不是 HAL Init 的可配置项。
inline constexpr std::uint32_t canRxCapacity(const CAN_HandleTypeDef&, can::RxLocation location) noexcept {
    return location == can::RxLocation::FIFO0 || location == can::RxLocation::FIFO1 ? 3U : 0U;
}

} // namespace bsp::platform::st::detail

#endif // BSP_ST_CAN_ENABLED
