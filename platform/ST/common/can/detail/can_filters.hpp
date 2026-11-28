#pragma once

#include "BSP/platform/ST/common/hal_peripheral.hpp"

#if BSP_ST_CAN_ENABLED

#include <cstddef>
#include <cstdint>
#include "BSP/interface/types.hpp"

namespace bsp::platform::st::detail {

// 调用期间使用的局部描述，不保存过滤规则或分界的副本。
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

// HAL 无完整规则读取 API；只读硬件，再由调用方通过 HAL_CAN_ConfigFilter 写回。
// index 是本实例内部的序号，不是整个共享区域中的硬件编号。
inline Status readCanFilter(const CanFilterBanks& banks, std::size_t index,
                            CAN_FilterTypeDef& filter) noexcept {
    if (index >= banks.count) return Status::error;
    const auto bank = banks.first + static_cast<std::uint32_t>(index);
    const auto bit = std::uint32_t{1} << bank;
    const auto& registers = *banks.registers;
    const auto first = registers.sFilterRegister[bank].FR1;
    const auto second = registers.sFilterRegister[bank].FR2;
    filter = {};
    filter.FilterBank = bank;
    filter.SlaveStartFilterBank = banks.slave_start;
    filter.FilterMode = (registers.FM1R & bit) != 0 ? CAN_FILTERMODE_IDLIST : CAN_FILTERMODE_IDMASK;
    filter.FilterFIFOAssignment = (registers.FFA1R & bit) != 0 ? CAN_FILTER_FIFO1 : CAN_FILTER_FIFO0;
    filter.FilterActivation = (registers.FA1R & bit) != 0 ? CAN_FILTER_ENABLE : CAN_FILTER_DISABLE;
    if ((registers.FS1R & bit) != 0) {
        filter.FilterScale = CAN_FILTERSCALE_32BIT;
        filter.FilterIdLow = first & 0xFFFFU;
        filter.FilterIdHigh = first >> 16U;
        filter.FilterMaskIdLow = second & 0xFFFFU;
        filter.FilterMaskIdHigh = second >> 16U;
    } else {
        // 16 位模式中，HAL 把 ID 和 mask/list 的另一项交错放入 FR1/FR2。
        filter.FilterScale = CAN_FILTERSCALE_16BIT;
        filter.FilterIdLow = first & 0xFFFFU;
        filter.FilterMaskIdLow = first >> 16U;
        filter.FilterIdHigh = second & 0xFFFFU;
        filter.FilterMaskIdHigh = second >> 16U;
    }
    return Status::ok;
}

} // namespace bsp::platform::st::detail

#endif // BSP_ST_CAN_ENABLED
