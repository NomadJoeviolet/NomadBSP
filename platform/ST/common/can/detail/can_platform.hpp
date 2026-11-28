#pragma once

#include "BSP/platform/ST/common/hal_peripheral.hpp"

#if BSP_ST_CAN_ENABLED

#include "BSP/interface/peripheral/can/types.hpp"

namespace bsp::platform::st::detail {

// 六个 F 系列的 bxCAN 使用 PCLK1；不采用定时器的 APB 倍频规则。
inline std::uint32_t canClockHz(const CAN_HandleTypeDef&) noexcept {
    return HAL_RCC_GetPCLK1Freq();
}

// 两个接收 FIFO 各有三个槽位，容量不是 HAL Init 的可配置项。
inline constexpr std::uint32_t canRxCapacity(const CAN_HandleTypeDef&, can::RxLocation location) noexcept {
    return location == can::RxLocation::FIFO0 || location == can::RxLocation::FIFO1 ? 3U : 0U;
}

} // namespace bsp::platform::st::detail

#endif // BSP_ST_CAN_ENABLED
