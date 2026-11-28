#pragma once

#include "BSP/platform/ST/common/hal_peripheral.hpp"

#if BSP_ST_FDCAN_ENABLED

#include <cstdint>
#include "BSP/interface/peripheral/fdcan/types.hpp"

namespace bsp::platform::st::detail {

// H7 采用可编程 Message RAM 与独立 FDCAN_CCU 时钟校准/分频单元。
inline std::uint32_t fdcanClockHz(const FDCAN_HandleTypeDef&) noexcept {
    const auto configuration = READ_REG(FDCAN_CCU->CCFG);
    // BCC 为 0 时由自动校准产生时钟，本接口不推算该模式的瞬时频率。
    if ((configuration & FDCANCCU_CCFG_BCC) == 0U) return 0U;
    const auto encoded = (configuration & FDCANCCU_CCFG_CDIV) >> FDCANCCU_CCFG_CDIV_Pos;
    const auto divisor = encoded == 0U ? 1U : 2U * encoded;
    const auto clock_hz = HAL_RCCEx_GetPeriphCLKFreq(RCC_PERIPHCLK_FDCAN);
    return clock_hz % divisor == 0U ? clock_hz / divisor : 0U;
}

inline std::uint32_t fdcanRxCapacity(const FDCAN_HandleTypeDef& handle,
                                    fdcan::RxLocation location) noexcept {
    switch (location) {
    case fdcan::RxLocation::FIFO0: return handle.Init.RxFifo0ElmtsNbr;
    case fdcan::RxLocation::FIFO1: return handle.Init.RxFifo1ElmtsNbr;
    default: return 0;
    }
}

} // namespace bsp::platform::st::detail

#endif // BSP_ST_FDCAN_ENABLED
