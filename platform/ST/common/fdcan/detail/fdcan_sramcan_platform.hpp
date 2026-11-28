#pragma once

#include "BSP/platform/ST/common/hal_peripheral.hpp"

#if BSP_ST_FDCAN_ENABLED

#include <cstdint>
#include "BSP/interface/peripheral/fdcan/types.hpp"

namespace bsp::platform::st::detail {

// G0/G4/H5/H7RS 采用固化 SRAMCAN 布局与共享 CKDIV。HAL 只在初始化 FDCAN1 时设置它，
// 因而其他实例的 Init.ClockDivider 不一定等于实际共享分频。
inline std::uint32_t fdcanClockHz(const FDCAN_HandleTypeDef&) noexcept {
    const auto encoded = READ_BIT(FDCAN_CONFIG->CKDIV, FDCAN_CKDIV_PDIV)
                         >> FDCAN_CKDIV_PDIV_Pos;
    const auto divisor = encoded == 0U ? 1U : 2U * encoded;
    const auto clock_hz = HAL_RCCEx_GetPeriphCLKFreq(RCC_PERIPHCLK_FDCAN);
    // 不把整数除法的截断值当成准确频率；0 交由 readConfig 报错。
    return clock_hz % divisor == 0U ? clock_hz / divisor : 0U;
}

// 固化 SRAMCAN 系列的 HAL 为每个接收 FIFO 固定保留 3 项，Init 没有容量字段。
inline std::uint32_t fdcanRxCapacity(const FDCAN_HandleTypeDef&,
                                    fdcan::RxLocation location) noexcept {
    switch (location) {
    case fdcan::RxLocation::FIFO0:
    case fdcan::RxLocation::FIFO1: return 3U;
    default: return 0U;
    }
}

} // namespace bsp::platform::st::detail

#endif // BSP_ST_FDCAN_ENABLED
