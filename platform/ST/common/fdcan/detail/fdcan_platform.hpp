#pragma once

#include "BSP/platform/ST/common/hal_peripheral.hpp"

#if BSP_ST_FDCAN_ENABLED

#include <cstdint>
#include "BSP/interface/peripheral/fdcan/types.hpp"

namespace bsp::platform::st::detail {

template <class Handle>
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

template <class Handle>
inline std::uint32_t fdcanTxBuffersMask([[maybe_unused]] const Handle& handle) noexcept {
    if constexpr (SeriesTraits<ActiveSeries>::fdcan == FdcanArch::ccu) {
        const std::uint32_t count = handle.Init.TxBuffersNbr + handle.Init.TxFifoQueueElmtsNbr;
        if (count == 0U) return 0U;
        return count >= 32U ? 0xFFFFFFFFU : ((std::uint32_t{1} << count) - 1U);
    } else {
        return FDCAN_TX_BUFFER0 | FDCAN_TX_BUFFER1 | FDCAN_TX_BUFFER2;
    }
}

} // namespace bsp::platform::st::detail

#endif // BSP_ST_FDCAN_ENABLED
