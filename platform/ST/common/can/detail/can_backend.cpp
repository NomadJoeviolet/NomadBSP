#include "BSP/platform/ST/common/hal_peripheral.hpp"

#if BSP_ST_CAN_ENABLED

#include "BSP/interface/core/compiler.hpp"
#include "BSP/platform/ST/common/can/can_backend.hpp"
#include "BSP/platform/ST/common/can/detail/can_codec.hpp"
#include "BSP/platform/ST/common/hal_status.hpp"

namespace bsp::platform::st {
using detail::canFilterBanks;
using detail::statusOf;

// 仅配置本实例拥有的首个 bank；其他 bank 和 CAN1/CAN2 分界均保持原值。
BSP_WEAK Status configureFilters(CAN_HandleTypeDef& handle) noexcept {
    const auto banks = canFilterBanks(handle);
    if (banks.count == 0) return Status::error;
    CAN_FilterTypeDef filter{};
    filter.FilterBank = banks.first;
    filter.SlaveStartFilterBank = banks.slave_start;
    filter.FilterMode = CAN_FILTERMODE_IDMASK;
    filter.FilterScale = CAN_FILTERSCALE_32BIT;
    filter.FilterFIFOAssignment = CAN_FILTER_FIFO0;
    filter.FilterActivation = CAN_FILTER_ENABLE;
    // ID、IDE、RTR 的掩码均为零：标准/扩展、数据/远程帧都可接收。
    return statusOf(HAL_CAN_ConfigFilter(&handle, &filter));
}

BSP_WEAK Status configureNotifications(CAN_HandleTypeDef& handle) noexcept {
    // HAL 的 Bus-Off 处理还受 CAN_IT_ERROR 总开关控制。
    constexpr auto events = CAN_IT_RX_FIFO0_MSG_PENDING | CAN_IT_RX_FIFO1_MSG_PENDING |
                            CAN_IT_RX_FIFO0_OVERRUN | CAN_IT_RX_FIFO1_OVERRUN |
                            CAN_IT_TX_MAILBOX_EMPTY | CAN_IT_ERROR_WARNING |
                            CAN_IT_ERROR_PASSIVE | CAN_IT_BUSOFF |
                            CAN_IT_LAST_ERROR_CODE | CAN_IT_ERROR;
    return statusOf(HAL_CAN_ActivateNotification(&handle, events));
}
} // namespace bsp::platform::st

namespace bsp::platform::st::detail {

Status readConfig(const CAN_HandleTypeDef& handle, can::Config& config) noexcept {
    if (handle.Instance == nullptr || HAL_CAN_GetState(&handle) == HAL_CAN_STATE_RESET) return Status::error;
    const auto& init = handle.Init;

    can::OperatingMode mode{};
    switch (init.Mode) {
    case CAN_MODE_NORMAL:          mode = can::OperatingMode::normal; break;
    case CAN_MODE_LOOPBACK:        mode = can::OperatingMode::loopback; break;
    case CAN_MODE_SILENT:          mode = can::OperatingMode::silent; break;
    case CAN_MODE_SILENT_LOOPBACK: mode = can::OperatingMode::silent_loopback; break;
    default: return Status::error;
    }

    config = can::Config{
        .mode = mode,
        .timing = {
            .prescaler = static_cast<std::uint16_t>(init.Prescaler),
            .time_seg1 = static_cast<std::uint8_t>(((init.TimeSeg1 & CAN_BTR_TS1) >> CAN_BTR_TS1_Pos) + 1U),
            .time_seg2 = static_cast<std::uint8_t>(((init.TimeSeg2 & CAN_BTR_TS2) >> CAN_BTR_TS2_Pos) + 1U),
            .sjw = static_cast<std::uint8_t>(((init.SyncJumpWidth & CAN_BTR_SJW) >> CAN_BTR_SJW_Pos) + 1U),
        },
        .auto_retransmission = (init.AutoRetransmission == ENABLE),
    };
    return Status::ok;
}

Status writeConfig(CAN_HandleTypeDef& handle, bool& prepared, const can::Config& config) noexcept {
    if (handle.Instance == nullptr) return Status::error;
    if (const auto st = HAL_CAN_GetState(&handle); st != HAL_CAN_STATE_READY)
        return st == HAL_CAN_STATE_RESET ? Status::error : Status::busy;

    const auto& t = config.timing;
    if (t.prescaler < 1U || t.prescaler > 1024U || t.time_seg1 < 1U || t.time_seg1 > 16U ||
        t.time_seg2 < 1U || t.time_seg2 > 8U || t.sjw < 1U || t.sjw > 4U) return Status::error;

    std::uint32_t mode{};
    switch (config.mode) {
    case can::OperatingMode::normal:          mode = CAN_MODE_NORMAL; break;
    case can::OperatingMode::loopback:        mode = CAN_MODE_LOOPBACK; break;
    case can::OperatingMode::silent:          mode = CAN_MODE_SILENT; break;
    case can::OperatingMode::silent_loopback: mode = CAN_MODE_SILENT_LOOPBACK; break;
    default: return Status::error;
    }

    const auto prev = handle.Init;
    handle.Init.Mode = mode;
    handle.Init.Prescaler = t.prescaler;
    handle.Init.TimeSeg1 = (static_cast<std::uint32_t>(t.time_seg1) - 1U) << CAN_BTR_TS1_Pos;
    handle.Init.TimeSeg2 = (static_cast<std::uint32_t>(t.time_seg2) - 1U) << CAN_BTR_TS2_Pos;
    handle.Init.SyncJumpWidth = (static_cast<std::uint32_t>(t.sjw) - 1U) << CAN_BTR_SJW_Pos;
    handle.Init.AutoRetransmission = config.auto_retransmission ? ENABLE : DISABLE;
    if (HAL_CAN_Init(&handle) != HAL_OK) {
        handle.Init = prev;
        return Status::error;
    }
    prepared = false;
    return Status::ok;
}

Status setFilter(CAN_HandleTypeDef& handle, bool& prepared, const can::Filter& filter) noexcept {
    if (handle.Instance == nullptr) return Status::error;
    if (const auto st = HAL_CAN_GetState(&handle); st != HAL_CAN_STATE_READY)
        return st == HAL_CAN_STATE_RESET ? Status::error : Status::busy;

    const auto banks = canFilterBanks(handle);
    if (filter.index >= banks.count ||
        (filter.type != can::FilterType::mask && filter.type != can::FilterType::list) ||
        (filter.location != can::RxLocation::None && filter.location != can::RxLocation::FIFO0 &&
         filter.location != can::RxLocation::FIFO1)) {
        return Status::error;
    }

    std::uint32_t w1{}, w2{};
    if (filter.id_type == can::IdType::standard && filter.id1 <= 0x7FFU && filter.id2 <= 0x7FFU) {
        w1 = filter.id1 << 21U;
        w2 = (filter.id2 << 21U) | (filter.type == can::FilterType::mask ? (1U << 2U) : 0U);
    } else if (filter.id_type == can::IdType::extended && filter.id1 <= 0x1FFFFFFFU && filter.id2 <= 0x1FFFFFFFU) {
        w1 = (filter.id1 << 3U) | (1U << 2U);
        w2 = (filter.id2 << 3U) | (1U << 2U);
    } else {
        return Status::error;
    }

    if (!prepared) {
        if (const auto s = configureNotifications(handle); s != Status::ok) return s;
        prepared = true;
    }

    CAN_FilterTypeDef native{};
    native.FilterBank = banks.first + filter.index;
    native.SlaveStartFilterBank = banks.slave_start;
    native.FilterMode = filter.type == can::FilterType::mask ? CAN_FILTERMODE_IDMASK : CAN_FILTERMODE_IDLIST;
    native.FilterScale = CAN_FILTERSCALE_32BIT;
    native.FilterFIFOAssignment = filter.location == can::RxLocation::FIFO1 ? CAN_FILTER_FIFO1 : CAN_FILTER_FIFO0;
    native.FilterActivation = filter.location == can::RxLocation::None ? CAN_FILTER_DISABLE : CAN_FILTER_ENABLE;
    native.FilterIdHigh = static_cast<std::uint16_t>(w1 >> 16U);
    native.FilterIdLow = static_cast<std::uint16_t>(w1 & 0xFFFFU);
    native.FilterMaskIdHigh = static_cast<std::uint16_t>(w2 >> 16U);
    native.FilterMaskIdLow = static_cast<std::uint16_t>(w2 & 0xFFFFU);
    return statusOf(HAL_CAN_ConfigFilter(&handle, &native));
}

Status start(CAN_HandleTypeDef& handle, bool& prepared) noexcept {
    if (!prepared) {
        auto status = configureFilters(handle);
        if (status != Status::ok) return status;
        status = configureNotifications(handle);
        if (status != Status::ok) return status;
        prepared = true;
    }
    return statusOf(HAL_CAN_Start(&handle));
}

Status stop(CAN_HandleTypeDef& handle) noexcept {
    return statusOf(HAL_CAN_Stop(&handle));
}

Status transmit(CAN_HandleTypeDef& handle, const can::FrameHeader& header, const std::uint8_t* data) noexcept {
    const bool has_data = (header.frame_type == can::FrameType::data && header.length != 0U);
    if (has_data && data == nullptr) return Status::error;
    CAN_TxHeaderTypeDef native{};
    if (const auto status = CanCodec::encode(header, native); status != Status::ok) return status;
    std::uint8_t payload[8]{};
    if (has_data) {
        for (std::uint8_t i = 0; i < header.length; ++i) payload[i] = data[i];
    }
    std::uint32_t mailbox{};
    return statusOf(HAL_CAN_AddTxMessage(&handle, &native, payload, &mailbox));
}

Status receive(CAN_HandleTypeDef& handle, can::RxLocation location,
               can::FrameHeader& header, std::uint8_t* data) noexcept {
    if (data == nullptr) return Status::error;
    std::uint32_t fifo;
    switch (location) {
    case can::RxLocation::FIFO0: fifo = CAN_RX_FIFO0; break;
    case can::RxLocation::FIFO1: fifo = CAN_RX_FIFO1; break;
    default: return Status::error;
    }
    CAN_RxHeaderTypeDef native{};
    const auto status = statusOf(HAL_CAN_GetRxMessage(&handle, fifo, &native, data));
    if (status != Status::ok) return status;
    return CanCodec::decode(native, header);
}

std::uint32_t txFree(CAN_HandleTypeDef& handle) noexcept {
    return HAL_CAN_GetTxMailboxesFreeLevel(&handle);
}

std::uint32_t rxPending(CAN_HandleTypeDef& handle, can::RxLocation location) noexcept {
    switch (location) {
    case can::RxLocation::FIFO0: return HAL_CAN_GetRxFifoFillLevel(&handle, CAN_RX_FIFO0);
    case can::RxLocation::FIFO1: return HAL_CAN_GetRxFifoFillLevel(&handle, CAN_RX_FIFO1);
    default: return 0;
    }
}

std::uint32_t rxFree(CAN_HandleTypeDef& handle, can::RxLocation location) noexcept {
    const auto capacity = canRxCapacity(handle, location);
    return capacity == 0 ? 0 : capacity - rxPending(handle, location);
}

can::ErrorFlags getError(const CAN_HandleTypeDef& handle) noexcept {
    const auto native = HAL_CAN_GetError(&handle);
    constexpr auto overrun = HAL_CAN_ERROR_RX_FOV0 | HAL_CAN_ERROR_RX_FOV1;
    constexpr auto arbitration = HAL_CAN_ERROR_TX_ALST0 | HAL_CAN_ERROR_TX_ALST1 | HAL_CAN_ERROR_TX_ALST2;
    constexpr auto txError = HAL_CAN_ERROR_TX_TERR0 | HAL_CAN_ERROR_TX_TERR1 | HAL_CAN_ERROR_TX_TERR2;
    constexpr auto known = HAL_CAN_ERROR_EWG | HAL_CAN_ERROR_EPV | HAL_CAN_ERROR_BOF |
                           HAL_CAN_ERROR_STF | HAL_CAN_ERROR_FOR | HAL_CAN_ERROR_ACK |
                           HAL_CAN_ERROR_BR | HAL_CAN_ERROR_BD | HAL_CAN_ERROR_CRC |
                           overrun | arbitration | txError;
    auto flags = can::ErrorFlags::none;
    if ((native & HAL_CAN_ERROR_EWG) != 0U) flags |= can::ErrorFlags::error_warning;
    if ((native & HAL_CAN_ERROR_EPV) != 0U) flags |= can::ErrorFlags::error_passive;
    if ((native & HAL_CAN_ERROR_BOF) != 0U) flags |= can::ErrorFlags::bus_off;
    if ((native & HAL_CAN_ERROR_STF) != 0U) flags |= can::ErrorFlags::stuff;
    if ((native & HAL_CAN_ERROR_FOR) != 0U) flags |= can::ErrorFlags::form;
    if ((native & HAL_CAN_ERROR_ACK) != 0U) flags |= can::ErrorFlags::ack;
    if ((native & HAL_CAN_ERROR_BR) != 0U) flags |= can::ErrorFlags::bit_recessive;
    if ((native & HAL_CAN_ERROR_BD) != 0U) flags |= can::ErrorFlags::bit_dominant;
    if ((native & HAL_CAN_ERROR_CRC) != 0U) flags |= can::ErrorFlags::crc;
    if ((native & overrun) != 0U) flags |= can::ErrorFlags::overrun;
    if ((native & arbitration) != 0U) flags |= can::ErrorFlags::tx_arbitration_lost;
    if ((native & txError) != 0U) flags |= can::ErrorFlags::tx_error;
    // 保留未知 HAL 位的存在性，不让新增错误静默消失。
    if ((native & ~known) != 0U) flags |= can::ErrorFlags::other;
    return flags;
}

#if USE_HAL_CAN_REGISTER_CALLBACKS == 1
Status bindErrorHandler(CAN_HandleTypeDef& handle, NativeHandler handler) noexcept {
    return statusOf(HAL_CAN_RegisterCallback(&handle, HAL_CAN_ERROR_CB_ID, handler));
}

Status bindRxFifo0Handler(CAN_HandleTypeDef& handle, NativeHandler handler) noexcept {
    return statusOf(HAL_CAN_RegisterCallback(&handle, HAL_CAN_RX_FIFO0_MSG_PENDING_CB_ID, handler));
}

Status bindRxFifo1Handler(CAN_HandleTypeDef& handle, NativeHandler handler) noexcept {
    return statusOf(HAL_CAN_RegisterCallback(&handle, HAL_CAN_RX_FIFO1_MSG_PENDING_CB_ID, handler));
}

Status bindTxCompleteHandler(CAN_HandleTypeDef& handle, NativeHandler handler) noexcept {
    auto status = statusOf(HAL_CAN_RegisterCallback(&handle, HAL_CAN_TX_MAILBOX0_COMPLETE_CB_ID, handler));
    if (status != Status::ok) return status;
    status = statusOf(HAL_CAN_RegisterCallback(&handle, HAL_CAN_TX_MAILBOX1_COMPLETE_CB_ID, handler));
    if (status != Status::ok) return status;
    return statusOf(HAL_CAN_RegisterCallback(&handle, HAL_CAN_TX_MAILBOX2_COMPLETE_CB_ID, handler));
}
#endif

} // namespace bsp::platform::st::detail

#endif // BSP_ST_CAN_ENABLED
