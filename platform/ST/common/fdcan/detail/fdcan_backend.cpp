#include "BSP/platform/ST/common/hal_peripheral.hpp"

#if BSP_ST_FDCAN_ENABLED

#include "BSP/interface/core/compiler.hpp"
#include "BSP/platform/ST/common/fdcan/fdcan_backend.hpp"
#include "BSP/platform/ST/common/fdcan/detail/fdcan_codec.hpp"
#include "BSP/platform/ST/common/hal_status.hpp"

namespace bsp::platform::st::detail {
namespace {

constexpr std::uint32_t kFdcanSoftErrors =
    HAL_FDCAN_ERROR_TIMEOUT | HAL_FDCAN_ERROR_NOT_INITIALIZED |
    HAL_FDCAN_ERROR_NOT_READY | HAL_FDCAN_ERROR_NOT_STARTED |
    HAL_FDCAN_ERROR_NOT_SUPPORTED | HAL_FDCAN_ERROR_PARAM |
    HAL_FDCAN_ERROR_PENDING | HAL_FDCAN_ERROR_FIFO_EMPTY |
    HAL_FDCAN_ERROR_FIFO_FULL;

fdcan::ErrorFlags mapError(std::uint32_t native) noexcept {
    using Flags = fdcan::ErrorFlags;
    native &= ~kFdcanSoftErrors;
    auto flags = Flags::none;
    if ((native & HAL_FDCAN_ERROR_RAM_ACCESS) != 0U) flags |= Flags::ram_access;
    if ((native & HAL_FDCAN_ERROR_RAM_WDG) != 0U) flags |= Flags::ram_watchdog;
    if ((native & HAL_FDCAN_ERROR_PROTOCOL_ARBT) != 0U) flags |= Flags::arbitration_protocol;
    if ((native & HAL_FDCAN_ERROR_PROTOCOL_DATA) != 0U) flags |= Flags::data_protocol;
    if ((native & HAL_FDCAN_ERROR_LOG_OVERFLOW) != 0U) flags |= Flags::error_log_overflow;
    if ((native & HAL_FDCAN_ERROR_RESERVED_AREA) != 0U) flags |= Flags::reserved_address;
    constexpr auto known = HAL_FDCAN_ERROR_RAM_ACCESS | HAL_FDCAN_ERROR_RAM_WDG |
        HAL_FDCAN_ERROR_PROTOCOL_ARBT | HAL_FDCAN_ERROR_PROTOCOL_DATA |
        HAL_FDCAN_ERROR_LOG_OVERFLOW | HAL_FDCAN_ERROR_RESERVED_AREA;
    if ((native & ~known) != 0U) flags |= Flags::other;
    return flags;
}

void clearErrorBits(FDCAN_HandleTypeDef& handle, std::uint32_t mask) noexcept {
    const std::uint32_t primask = __get_PRIMASK();
    __disable_irq();
    handle.ErrorCode &= ~mask;
    __set_PRIMASK(primask);
}

} // namespace
} // namespace bsp::platform::st::detail

namespace bsp::platform::st {
using detail::fdcanRxCapacity;
using detail::fdcanTxBuffersMask;
using detail::statusOf;

// 标准和扩展过滤器仅在对应槽数大于 0 时分别使用第 0 项，全部接收到 FIFO0。
BSP_WEAK Status configureFilters(FDCAN_HandleTypeDef& handle) noexcept {
    if (handle.Init.StdFiltersNbr > 0U) {
        FDCAN_FilterTypeDef filter{};
        filter.IdType = FDCAN_STANDARD_ID;
        filter.FilterType = FDCAN_FILTER_MASK;
        filter.FilterConfig = FDCAN_FILTER_TO_RXFIFO0;
        const auto status = statusOf(HAL_FDCAN_ConfigFilter(&handle, &filter));
        if (status != Status::ok) return status;
    }

    if (handle.Init.ExtFiltersNbr > 0U) {
        FDCAN_FilterTypeDef filter{};
        filter.IdType = FDCAN_EXTENDED_ID;
        filter.FilterType = FDCAN_FILTER_RANGE;
        filter.FilterConfig = FDCAN_FILTER_TO_RXFIFO0;
        filter.FilterID2 = 0x1FFFFFFFU;
        const auto status = statusOf(HAL_FDCAN_ConfigFilter(&handle, &filter));
        if (status != Status::ok) return status;
    }

    return statusOf(HAL_FDCAN_ConfigGlobalFilter(&handle,
        FDCAN_ACCEPT_IN_RX_FIFO0, FDCAN_ACCEPT_IN_RX_FIFO0,
        FDCAN_FILTER_REMOTE, FDCAN_FILTER_REMOTE));
}

// 默认使用 TX_COMPLETE 通知驱动软件发送队列补投，不要求分配 Tx Event FIFO。
BSP_WEAK Status configureNotifications(FDCAN_HandleTypeDef& handle) noexcept {
    const std::uint32_t tx_buffers = fdcanTxBuffersMask(handle);
    std::uint32_t events = FDCAN_IT_BUS_OFF |
        FDCAN_IT_ERROR_WARNING | FDCAN_IT_ERROR_PASSIVE |
        FDCAN_IT_RAM_ACCESS_FAILURE | FDCAN_IT_RAM_WATCHDOG |
        FDCAN_IT_ARB_PROTOCOL_ERROR | FDCAN_IT_DATA_PROTOCOL_ERROR |
        FDCAN_IT_ERROR_LOGGING_OVERFLOW | FDCAN_IT_RESERVED_ADDRESS_ACCESS;
    if (tx_buffers != 0U) events |= FDCAN_IT_TX_COMPLETE;
    if (fdcanRxCapacity(handle, fdcan::RxLocation::FIFO0) != 0U) events |= FDCAN_IT_RX_FIFO0_NEW_MESSAGE;
    if (fdcanRxCapacity(handle, fdcan::RxLocation::FIFO1) != 0U) events |= FDCAN_IT_RX_FIFO1_NEW_MESSAGE;
    return statusOf(HAL_FDCAN_ActivateNotification(&handle, events, tx_buffers));
}
} // namespace bsp::platform::st

namespace bsp::platform::st::detail {

Status readConfig(const FDCAN_HandleTypeDef& handle, fdcan::Config& config) noexcept {
    if (handle.Instance == nullptr || HAL_FDCAN_GetState(&handle) == HAL_FDCAN_STATE_RESET) return Status::error;
    const auto& init = handle.Init;

    fdcan::OperatingMode mode{};
    switch (init.Mode) {
    case FDCAN_MODE_NORMAL:               mode = fdcan::OperatingMode::normal; break;
    case FDCAN_MODE_RESTRICTED_OPERATION: mode = fdcan::OperatingMode::restricted; break;
    case FDCAN_MODE_BUS_MONITORING:       mode = fdcan::OperatingMode::bus_monitoring; break;
    case FDCAN_MODE_INTERNAL_LOOPBACK:    mode = fdcan::OperatingMode::internal_loopback; break;
    case FDCAN_MODE_EXTERNAL_LOOPBACK:    mode = fdcan::OperatingMode::external_loopback; break;
    default: return Status::error;
    }

    fdcan::FrameFormat format{};
    switch (init.FrameFormat) {
    case FDCAN_FRAME_CLASSIC:   format = fdcan::FrameFormat::classic; break;
    case FDCAN_FRAME_FD_NO_BRS: format = fdcan::FrameFormat::fd; break;
    case FDCAN_FRAME_FD_BRS:    format = fdcan::FrameFormat::fd_brs; break;
    default: return Status::error;
    }

    config = fdcan::Config{
        .mode = mode,
        .frame_format = format,
        .nominal_timing = {
            .prescaler = static_cast<std::uint16_t>(init.NominalPrescaler),
            .time_seg1 = static_cast<std::uint16_t>(init.NominalTimeSeg1),
            .time_seg2 = static_cast<std::uint8_t>(init.NominalTimeSeg2),
            .sjw = static_cast<std::uint8_t>(init.NominalSyncJumpWidth),
        },
        .data_timing = {
            .prescaler = static_cast<std::uint16_t>(init.DataPrescaler),
            .time_seg1 = static_cast<std::uint16_t>(init.DataTimeSeg1),
            .time_seg2 = static_cast<std::uint8_t>(init.DataTimeSeg2),
            .sjw = static_cast<std::uint8_t>(init.DataSyncJumpWidth),
        },
        .auto_retransmission = (init.AutoRetransmission == ENABLE),
    };
    return Status::ok;
}

Status writeConfig(FDCAN_HandleTypeDef& handle, bool& prepared, const fdcan::Config& config) noexcept {
    if (handle.Instance == nullptr) return Status::error;
    if (const auto st = HAL_FDCAN_GetState(&handle); st != HAL_FDCAN_STATE_READY)
        return st == HAL_FDCAN_STATE_RESET ? Status::error : Status::busy;

    const auto& nt = config.nominal_timing;
    const auto& dt = config.data_timing;
    if (!IS_FDCAN_NOMINAL_PRESCALER(nt.prescaler) || !IS_FDCAN_NOMINAL_TSEG1(nt.time_seg1) ||
        !IS_FDCAN_NOMINAL_TSEG2(nt.time_seg2) || !IS_FDCAN_NOMINAL_SJW(nt.sjw)) return Status::error;
    if (config.frame_format == fdcan::FrameFormat::fd_brs &&
        (!IS_FDCAN_DATA_PRESCALER(dt.prescaler) || !IS_FDCAN_DATA_TSEG1(dt.time_seg1) ||
         !IS_FDCAN_DATA_TSEG2(dt.time_seg2) || !IS_FDCAN_DATA_SJW(dt.sjw))) return Status::error;

    std::uint32_t mode{}, format{};
    switch (config.mode) {
    case fdcan::OperatingMode::normal:            mode = FDCAN_MODE_NORMAL; break;
    case fdcan::OperatingMode::restricted:        mode = FDCAN_MODE_RESTRICTED_OPERATION; break;
    case fdcan::OperatingMode::bus_monitoring:    mode = FDCAN_MODE_BUS_MONITORING; break;
    case fdcan::OperatingMode::internal_loopback: mode = FDCAN_MODE_INTERNAL_LOOPBACK; break;
    case fdcan::OperatingMode::external_loopback: mode = FDCAN_MODE_EXTERNAL_LOOPBACK; break;
    default: return Status::error;
    }
    switch (config.frame_format) {
    case fdcan::FrameFormat::classic: format = FDCAN_FRAME_CLASSIC; break;
    case fdcan::FrameFormat::fd:      format = FDCAN_FRAME_FD_NO_BRS; break;
    case fdcan::FrameFormat::fd_brs:  format = FDCAN_FRAME_FD_BRS; break;
    default: return Status::error;
    }

    const auto prev = handle.Init;
    handle.Init.Mode = mode;
    handle.Init.FrameFormat = format;
    handle.Init.AutoRetransmission = config.auto_retransmission ? ENABLE : DISABLE;
    handle.Init.NominalPrescaler = nt.prescaler;
    handle.Init.NominalTimeSeg1 = nt.time_seg1;
    handle.Init.NominalTimeSeg2 = nt.time_seg2;
    handle.Init.NominalSyncJumpWidth = nt.sjw;
    if (format == FDCAN_FRAME_FD_BRS) {
        handle.Init.DataPrescaler = dt.prescaler;
        handle.Init.DataTimeSeg1 = dt.time_seg1;
        handle.Init.DataTimeSeg2 = dt.time_seg2;
        handle.Init.DataSyncJumpWidth = dt.sjw;
    }
    if (HAL_FDCAN_Init(&handle) != HAL_OK) {
        handle.Init = prev;
        return Status::error;
    }
    prepared = false;
    return Status::ok;
}

Status setFilter(FDCAN_HandleTypeDef& handle, bool& prepared, const fdcan::Filter& filter) noexcept {
    if (handle.Instance == nullptr || handle.Init.TxFifoQueueMode != FDCAN_TX_FIFO_OPERATION) return Status::error;
    if (const auto st = HAL_FDCAN_GetState(&handle); st != HAL_FDCAN_STATE_READY)
        return st == HAL_FDCAN_STATE_RESET ? Status::error : Status::busy;

    const bool std_id = (filter.id_type == fdcan::IdType::standard);
    if (!std_id && filter.id_type != fdcan::IdType::extended) return Status::error;
    const std::uint32_t max_id = std_id ? 0x7FFU : 0x1FFFFFFFU;
    if (filter.index >= (std_id ? handle.Init.StdFiltersNbr : handle.Init.ExtFiltersNbr) ||
        filter.id1 > max_id || filter.id2 > max_id) return Status::error;

    std::uint32_t ftype{}, fcfg{};
    switch (filter.type) {
    case fdcan::FilterType::range: ftype = FDCAN_FILTER_RANGE; break;
    case fdcan::FilterType::dual:  ftype = FDCAN_FILTER_DUAL; break;
    case fdcan::FilterType::mask:  ftype = FDCAN_FILTER_MASK; break;
    default: return Status::error;
    }
    switch (filter.location) {
    case fdcan::RxLocation::None:  fcfg = FDCAN_FILTER_DISABLE; break;
    case fdcan::RxLocation::FIFO0: fcfg = FDCAN_FILTER_TO_RXFIFO0; break;
    case fdcan::RxLocation::FIFO1: fcfg = FDCAN_FILTER_TO_RXFIFO1; break;
    default: return Status::error;
    }
    if (filter.location != fdcan::RxLocation::None &&
        (fdcanRxCapacity(handle, filter.location) == 0U ||
         (filter.type == fdcan::FilterType::range && filter.id1 > filter.id2))) {
        return Status::error;
    }

    if (HAL_FDCAN_ConfigGlobalFilter(&handle, FDCAN_REJECT, FDCAN_REJECT,
                                     FDCAN_FILTER_REMOTE, FDCAN_FILTER_REMOTE) != HAL_OK) {
        return Status::error;
    }
    if (!prepared) {
        if (const auto s = configureNotifications(handle); s != Status::ok) return s;
        prepared = true;
    }

    FDCAN_FilterTypeDef native{};
    native.IdType = std_id ? FDCAN_STANDARD_ID : FDCAN_EXTENDED_ID;
    native.FilterIndex = filter.index;
    native.FilterType = ftype;
    native.FilterConfig = fcfg;
    native.FilterID1 = filter.id1;
    native.FilterID2 = filter.id2;
    return statusOf(HAL_FDCAN_ConfigFilter(&handle, &native));
}

Status start(FDCAN_HandleTypeDef& handle, bool& prepared) noexcept {
    if (!prepared) {
        if (handle.Init.TxFifoQueueMode != FDCAN_TX_FIFO_OPERATION) return Status::error;
        auto status = configureFilters(handle);
        if (status != Status::ok) return status;

        status = configureNotifications(handle);
        if (status != Status::ok) return status;
        prepared = true;
    }
    return statusOf(HAL_FDCAN_Start(&handle));
}

Status stop(FDCAN_HandleTypeDef& handle) noexcept {
    return statusOf(HAL_FDCAN_Stop(&handle));
}

fdcan::ErrorFlags getError(const FDCAN_HandleTypeDef& handle) noexcept {
    return mapError(HAL_FDCAN_GetError(&handle));
}

fdcan::ErrorFlags consumeError(FDCAN_HandleTypeDef& handle) noexcept {
    const std::uint32_t primask = __get_PRIMASK();
    __disable_irq();
    const auto native = handle.ErrorCode;
    handle.ErrorCode = HAL_FDCAN_ERROR_NONE;
    __set_PRIMASK(primask);
    return mapError(native);
}

fdcan::ErrorFlags getErrorStatus(const FDCAN_HandleTypeDef& handle, std::uint32_t events) noexcept {
    FDCAN_ProtocolStatusTypeDef status{};
    if (HAL_FDCAN_GetProtocolStatus(&handle, &status) != HAL_OK) return fdcan::ErrorFlags::none;
    auto flags = fdcan::ErrorFlags::none;
    if ((events & FDCAN_IT_BUS_OFF) && status.BusOff) flags |= fdcan::ErrorFlags::bus_off;
    if ((events & FDCAN_IT_ERROR_WARNING) && status.Warning) flags |= fdcan::ErrorFlags::warning;
    if ((events & FDCAN_IT_ERROR_PASSIVE) && status.ErrorPassive) flags |= fdcan::ErrorFlags::passive;
    return flags;
}

Status transmit(FDCAN_HandleTypeDef& handle, const fdcan::FrameHeader& header,
                const std::uint8_t* data) noexcept {
    const bool has_data = (header.frame_type == fdcan::FrameType::data && header.length != 0U);
    if (has_data && data == nullptr) return Status::error;
    FDCAN_TxHeaderTypeDef native{};
    if (const auto status = FdcanCodec::encode(header, native); status != Status::ok) return status;
    alignas(4) std::uint8_t payload[64]{};
    if (has_data) {
        for (std::uint8_t i = 0; i < header.length; ++i) payload[i] = data[i];
    }
    const auto hal_st = HAL_FDCAN_AddMessageToTxFifoQ(&handle, &native, payload);
    if (hal_st != HAL_OK && (handle.ErrorCode & HAL_FDCAN_ERROR_FIFO_FULL) != 0U) {
        clearErrorBits(handle, HAL_FDCAN_ERROR_FIFO_FULL);
        return Status::busy;
    }
    return statusOf(hal_st);
}

Status receive(FDCAN_HandleTypeDef& handle, fdcan::RxLocation location,
               fdcan::FrameHeader& header, std::uint8_t* data) noexcept {
    if (data == nullptr) return Status::error;
    std::uint32_t fifo;
    switch (location) {
    case fdcan::RxLocation::FIFO0: fifo = FDCAN_RX_FIFO0; break;
    case fdcan::RxLocation::FIFO1: fifo = FDCAN_RX_FIFO1; break;
    default: return Status::error;
    }
    FDCAN_RxHeaderTypeDef native{};
    const auto hal_st = HAL_FDCAN_GetRxMessage(&handle, fifo, &native, data);
    if (hal_st != HAL_OK) {
        if ((handle.ErrorCode & HAL_FDCAN_ERROR_FIFO_EMPTY) != 0U) {
            clearErrorBits(handle, HAL_FDCAN_ERROR_FIFO_EMPTY);
        }
        return statusOf(hal_st);
    }
    return FdcanCodec::decode(native, header);
}

std::uint32_t txFree(FDCAN_HandleTypeDef& handle) noexcept {
    return HAL_FDCAN_GetTxFifoFreeLevel(&handle);
}

std::uint32_t rxPending(FDCAN_HandleTypeDef& handle, fdcan::RxLocation location) noexcept {
    switch (location) {
    case fdcan::RxLocation::FIFO0: return HAL_FDCAN_GetRxFifoFillLevel(&handle, FDCAN_RX_FIFO0);
    case fdcan::RxLocation::FIFO1: return HAL_FDCAN_GetRxFifoFillLevel(&handle, FDCAN_RX_FIFO1);
    default: return 0;
    }
}

std::uint32_t rxFree(FDCAN_HandleTypeDef& handle, fdcan::RxLocation location) noexcept {
    return fdcanRxCapacity(handle, location) - rxPending(handle, location);
}

#if USE_HAL_FDCAN_REGISTER_CALLBACKS == 1
Status bindErrorHandler(FDCAN_HandleTypeDef& handle, NativeFdcanHandler error,
                        NativeFdcanEventHandler status) noexcept {
    const auto st = statusOf(HAL_FDCAN_RegisterCallback(&handle, HAL_FDCAN_ERROR_CALLBACK_CB_ID, error));
    if (st != Status::ok) return st;
    return statusOf(HAL_FDCAN_RegisterErrorStatusCallback(&handle, status));
}

Status bindRxFifo0Handler(FDCAN_HandleTypeDef& handle, NativeFdcanEventHandler handler) noexcept {
    return statusOf(HAL_FDCAN_RegisterRxFifo0Callback(&handle, handler));
}

Status bindRxFifo1Handler(FDCAN_HandleTypeDef& handle, NativeFdcanEventHandler handler) noexcept {
    return statusOf(HAL_FDCAN_RegisterRxFifo1Callback(&handle, handler));
}

Status bindTxCompleteHandler(FDCAN_HandleTypeDef& handle, NativeFdcanEventHandler handler) noexcept {
    return statusOf(HAL_FDCAN_RegisterTxBufferCompleteCallback(&handle, handler));
}
#endif

} // namespace bsp::platform::st::detail

#endif // BSP_ST_FDCAN_ENABLED
