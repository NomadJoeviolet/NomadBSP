#pragma once

#include "BSP/platform/ST/common/hal_peripheral.hpp"

#if BSP_ST_FDCAN_ENABLED

#include <cstdint>
#include "BSP/interface/peripheral/fdcan/types.hpp"

namespace bsp::platform::st::detail {

inline std::uint32_t fdcanClockHz(const FDCAN_HandleTypeDef&) noexcept {
    if constexpr (SeriesTraits<ActiveSeries>::fdcan == FdcanArch::ccu) {
#if defined(FDCAN_CCU)
        const auto configuration = READ_REG(FDCAN_CCU->CCFG);
        // BCC 为 0 时由自动校准产生时钟，本接口不推算该模式的瞬时频率。
        if ((configuration & FDCANCCU_CCFG_BCC) == 0U) return 0U;
        const auto encoded = (configuration & FDCANCCU_CCFG_CDIV) >> FDCANCCU_CCFG_CDIV_Pos;
        const auto divisor = encoded == 0U ? 1U : 2U * encoded;
        return HAL_RCCEx_GetPeriphCLKFreq(RCC_PERIPHCLK_FDCAN) / divisor;
#else
        return 0U;
#endif
    } else {
#if defined(FDCAN_CONFIG)
        const auto encoded = READ_BIT(FDCAN_CONFIG->CKDIV, FDCAN_CKDIV_PDIV)
                             >> FDCAN_CKDIV_PDIV_Pos;
        const auto divisor = encoded == 0U ? 1U : 2U * encoded;
        return HAL_RCCEx_GetPeriphCLKFreq(RCC_PERIPHCLK_FDCAN) / divisor;
#else
        return 0U;
#endif
    }
}

template<class Handle>
inline std::uint32_t fdcanRxCapacity([[maybe_unused]] const Handle& handle,
                                     fdcan::RxLocation location) noexcept {
    if constexpr (SeriesTraits<ActiveSeries>::fdcan == FdcanArch::ccu) {
        switch (location) {
        case fdcan::RxLocation::FIFO0: return handle.Init.RxFifo0ElmtsNbr;
        case fdcan::RxLocation::FIFO1: return handle.Init.RxFifo1ElmtsNbr;
        default: return 0U;
        }
    } else {
        switch (location) {
        case fdcan::RxLocation::FIFO0:
        case fdcan::RxLocation::FIFO1: return 3U;
        default: return 0U;
        }
    }
}

} // namespace bsp::platform::st::detail

#endif // BSP_ST_FDCAN_ENABLED
