#include "BSP/platform/ST/common/hal_peripheral.hpp"

#if BSP_ST_CAN_ENABLED

#include "BSP/interface/core/compiler.hpp"
#include "BSP/platform/ST/common/can/can_backend.hpp"
#include "BSP/platform/ST/common/can/detail/can_codec.hpp"
#include "BSP/platform/ST/common/can/detail/can_filters.hpp"
#include "BSP/platform/ST/common/hal_status.hpp"

namespace bsp::platform::st::detail {
namespace {

// 段参数已经转换成实际 TQ；分步整数除法避免乘法溢出。
std::uint32_t bitrate(std::uint32_t divider, std::uint32_t seg1,
                      std::uint32_t seg2, std::uint32_t clock_hz) noexcept {
    if (clock_hz == 0U || divider == 0U || divider > 1024U) return 0U;
    const auto quanta = 1U + seg1 + seg2;
    return (clock_hz / divider) / quanta;
}

} // namespace
} // namespace bsp::platform::st::detail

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
    const auto banks = canFilterBanks(handle);
    if (banks.count == 0 || (!config.filters.empty() && config.filters.size() != banks.count)) {
        return Status::error;
    }

    const auto& init = handle.Init;
    // CAN 的 HAL 时序常量是 BTR 位编码；不能像 FDCAN 一样直接用字段相加。
    if ((init.TimeSeg1 & ~CAN_BTR_TS1) != 0 || (init.TimeSeg2 & ~CAN_BTR_TS2) != 0 ||
        (init.SyncJumpWidth & ~CAN_BTR_SJW) != 0) return Status::error;
    const std::uint32_t seg1 = ((init.TimeSeg1 & CAN_BTR_TS1) >> CAN_BTR_TS1_Pos) + 1U;
    const std::uint32_t seg2 = ((init.TimeSeg2 & CAN_BTR_TS2) >> CAN_BTR_TS2_Pos) + 1U;
    const std::uint32_t sjw = ((init.SyncJumpWidth & CAN_BTR_SJW) >> CAN_BTR_SJW_Pos) + 1U;
    const auto rate = bitrate(init.Prescaler, seg1, seg2, canClockHz(handle));
    if (rate == 0) return Status::error;
    config.timing = {rate, seg1, seg2, sjw};

    for (std::size_t index = 0; index < config.filters.size(); ++index) {
        CAN_FilterTypeDef filter{};
        const auto status = readCanFilter(banks, index, filter);
        if (status != Status::ok) return status;
        config.filters[index] = filter.FilterMode == CAN_FILTERMODE_IDMASK
            ? can::FilterType::mask : can::FilterType::list;
    }
    return Status::ok;
}

Status writeConfig(CAN_HandleTypeDef& handle, const can::Config& config) noexcept {
    const auto banks = canFilterBanks(handle);
    if (banks.count == 0 || config.filters.size() != banks.count) return Status::error;
    // 先检查全部形式；无效输入不应让前面几组已经写入。
    for (const auto type : config.filters) {
        if (type != can::FilterType::mask && type != can::FilterType::list) return Status::error;
    }

    for (std::size_t index = 0; index < config.filters.size(); ++index) {
        CAN_FilterTypeDef filter{};
        auto status = readCanFilter(banks, index, filter);
        if (status != Status::ok) return status;
        const auto mode = config.filters[index] == can::FilterType::mask
            ? CAN_FILTERMODE_IDMASK : CAN_FILTERMODE_IDLIST;
        if (filter.FilterMode == mode) continue;
        filter.FilterMode = mode;
        status = statusOf(HAL_CAN_ConfigFilter(&handle, &filter));
        if (status != Status::ok) return status;
    }
    return Status::ok;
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
