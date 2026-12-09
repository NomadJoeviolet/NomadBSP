#include "BSP/platform/ST/common/hal_peripheral.hpp"

#if BSP_ST_FDCAN_ENABLED

#include "BSP/interface/core/compiler.hpp"
#include "BSP/platform/ST/common/fdcan/fdcan_backend.hpp"
#include "BSP/platform/ST/common/fdcan/detail/fdcan_codec.hpp"
#include "BSP/platform/ST/common/fdcan/detail/fdcan_filters.hpp"
#include "BSP/platform/ST/common/hal_status.hpp"

namespace bsp::platform::st::detail {
namespace {
// 一个 bit 包含固定 1 TQ 同步段、TimeSeg1 和 TimeSeg2；SJW 不计入 bit 长度。
std::uint32_t bitrate(std::uint32_t divider, std::uint32_t seg1,
                      std::uint32_t seg2, std::uint32_t clock_hz) noexcept {
    if (clock_hz == 0U || divider == 0U) return 0U;
    const auto quanta = 1ULL + seg1 + seg2;
    return static_cast<std::uint32_t>((clock_hz / divider) / quanta);
}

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

    // 一次设置两类未匹配帧和远程帧策略；FILTER_REMOTE 表示参与正常过滤。
    return statusOf(HAL_FDCAN_ConfigGlobalFilter(&handle,
        FDCAN_ACCEPT_IN_RX_FIFO0, FDCAN_ACCEPT_IN_RX_FIFO0,
        FDCAN_FILTER_REMOTE, FDCAN_FILTER_REMOTE));
}

// 通知策略独立于过滤策略；应用可以提供同签名的强定义覆盖。
// Tx Event FIFO 由平台初始化分配，通知无需指定发送 Buffer 编号。
BSP_WEAK Status configureNotifications(FDCAN_HandleTypeDef& handle) noexcept {
    std::uint32_t events = FDCAN_IT_TX_EVT_FIFO_NEW_DATA | FDCAN_IT_BUS_OFF |
        FDCAN_IT_ERROR_WARNING | FDCAN_IT_ERROR_PASSIVE |
        FDCAN_IT_RAM_ACCESS_FAILURE | FDCAN_IT_RAM_WATCHDOG |
        FDCAN_IT_ARB_PROTOCOL_ERROR | FDCAN_IT_DATA_PROTOCOL_ERROR |
        FDCAN_IT_ERROR_LOGGING_OVERFLOW | FDCAN_IT_RESERVED_ADDRESS_ACCESS;
    if (fdcanRxCapacity(handle, fdcan::RxLocation::FIFO0) != 0) events |= FDCAN_IT_RX_FIFO0_NEW_MESSAGE;
    if (fdcanRxCapacity(handle, fdcan::RxLocation::FIFO1) != 0) events |= FDCAN_IT_RX_FIFO1_NEW_MESSAGE;
    return statusOf(HAL_FDCAN_ActivateNotification(&handle, events, 0));
}
} // namespace bsp::platform::st

namespace bsp::platform::st::detail {

Status readConfig(const FDCAN_HandleTypeDef& handle, fdcan::Config& config) noexcept {
    // 非空数组须覆盖全部已分配槽：先标准、后扩展，各自按硬件索引升序；空 span 仅回读格式与时序。
    const auto count = static_cast<std::size_t>(handle.Init.StdFiltersNbr) + handle.Init.ExtFiltersNbr;
    if (!config.filters.empty() && config.filters.size() != count) return Status::error;

    const auto& init = handle.Init;
    fdcan::FrameFormat format{};
    switch (init.FrameFormat) {
    case FDCAN_FRAME_CLASSIC: format = fdcan::FrameFormat::classic; break;
    case FDCAN_FRAME_FD_NO_BRS: format = fdcan::FrameFormat::fd; break;
    case FDCAN_FRAME_FD_BRS: format = fdcan::FrameFormat::fd_brs; break;
    default: return Status::error;
    }

    const auto clock_hz = fdcanClockHz(handle);
    const auto nominal = bitrate(init.NominalPrescaler, init.NominalTimeSeg1,
                                 init.NominalTimeSeg2, clock_hz);
    if (nominal == 0) return Status::error;

    // 未开启 BRS 时不使用独立数据段时序，读回的 data 表示为零值。
    fdcan::BitTiming data{};
    if (format == fdcan::FrameFormat::fd_brs) {
        const auto rate = bitrate(init.DataPrescaler, init.DataTimeSeg1,
                                  init.DataTimeSeg2, clock_hz);
        if (rate == 0) return Status::error;
        data = {rate, init.DataTimeSeg1, init.DataTimeSeg2, init.DataSyncJumpWidth};
    }
    // 分别写入值字段，保留 config.filters 指向的调用者存储。
    config.format = format;
    config.timing = {
        {nominal, init.NominalTimeSeg1, init.NominalTimeSeg2, init.NominalSyncJumpWidth}, data};

    if (!config.filters.empty()) {
        for (std::size_t i = 0; i < count; ++i) {
            FDCAN_FilterTypeDef filter{};
            if (const auto status = readFdcanFilter(handle, i, filter); status != Status::ok) return status;
            switch (filter.FilterType) {
            case FDCAN_FILTER_RANGE: config.filters[i] = fdcan::FilterType::range; break;
            case FDCAN_FILTER_MASK: config.filters[i] = fdcan::FilterType::mask; break;
            default: return Status::error;
            }
        }
    }
    return Status::ok;
}

Status writeConfig(FDCAN_HandleTypeDef& handle, const fdcan::Config& config) noexcept {
    const auto count = static_cast<std::size_t>(handle.Init.StdFiltersNbr) + handle.Init.ExtFiltersNbr;
    if (config.filters.size() != count) return Status::error;
    // 先检查全部形式，避免无效输入导致前面的规则已经被修改。
    for (const auto type : config.filters) {
        if (type != fdcan::FilterType::range && type != fdcan::FilterType::mask) return Status::error;
    }

    for (std::size_t index = 0; index < config.filters.size(); ++index) {
        // 每次从硬件取当前规则；失败重试时自然跳过此前已成功写入的项。
        FDCAN_FilterTypeDef filter{};
        if (const auto status = readFdcanFilter(handle, index, filter); status != Status::ok) return status;
        const auto native_type = config.filters[index] == fdcan::FilterType::range
            ? FDCAN_FILTER_RANGE : FDCAN_FILTER_MASK;
        if (filter.FilterType == native_type) continue;

        filter.FilterType = native_type;
        const auto status = statusOf(HAL_FDCAN_ConfigFilter(&handle, &filter));
        if (status != Status::ok) return status;
    }
    return Status::ok;
}

Status start(FDCAN_HandleTypeDef& handle, bool& prepared) noexcept {
    if (!prepared) {
        // 本轮只支持 FIFO；模式由平台初始化决定，不在运行时切换。
        if (handle.Init.TxFifoQueueMode != FDCAN_TX_FIFO_OPERATION) return Status::error;
        auto status = configureFilters(handle);
        if (status != Status::ok) return status;

        status = configureNotifications(handle);
        if (status != Status::ok) return status;
        // 准备成功即保留；HAL_Start 失败也无需重做已完成的配置。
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
    // HAL 读取同时消费 LEC/DLEC 等诊断字段；此处只使用三个当前总线状态。
    if (HAL_FDCAN_GetProtocolStatus(&handle, &status) != HAL_OK) return fdcan::ErrorFlags::none;
    auto flags = fdcan::ErrorFlags::none;
    if ((events & FDCAN_IT_BUS_OFF) && status.BusOff) flags |= fdcan::ErrorFlags::bus_off;
    if ((events & FDCAN_IT_ERROR_WARNING) && status.Warning) flags |= fdcan::ErrorFlags::warning;
    if ((events & FDCAN_IT_ERROR_PASSIVE) && status.ErrorPassive) flags |= fdcan::ErrorFlags::passive;
    return flags;
}

Status transmit(FDCAN_HandleTypeDef& handle, const fdcan::FrameHeader& header,
                const std::uint8_t* data) noexcept {
    if (header.frame_type == fdcan::FrameType::data && header.length != 0U && data == nullptr) return Status::error;
    FDCAN_TxHeaderTypeDef native{};
    if (const auto status = FdcanCodec::encode(header, native); status != Status::ok) return status;
    const auto hal_st = HAL_FDCAN_AddMessageToTxFifoQ(&handle, &native, data);
    if (hal_st != HAL_OK && (handle.ErrorCode & HAL_FDCAN_ERROR_FIFO_FULL) != 0U) {
        clearErrorBits(handle, HAL_FDCAN_ERROR_FIFO_FULL);
        return Status::busy;
    }
    return statusOf(hal_st);
}

Status receive(FDCAN_HandleTypeDef& handle, fdcan::RxLocation location,
               fdcan::FrameHeader& header, std::uint8_t* data) noexcept {
    std::uint32_t fifo;
    switch (location) {
    case fdcan::RxLocation::FIFO0: fifo = FDCAN_RX_FIFO0; break;
    case fdcan::RxLocation::FIFO1: fifo = FDCAN_RX_FIFO1; break;
    default: return Status::error;  // None 或无效值，不读取硬件。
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

Status releaseTxEvents(FDCAN_HandleTypeDef& handle) noexcept {
    // HAL 没有发送事件数量查询接口；只读一次积压数量，避免追着新事件一直处理。
    const auto count = (handle.Instance->TXEFS & FDCAN_TXEFS_EFFL) >> FDCAN_TXEFS_EFFL_Pos;
    FDCAN_TxEventFifoTypeDef event{};
    for (std::uint32_t i = 0; i < count; ++i) {
        // GetTxEvent 读取一条记录并确认释放槽位；不以“读到空”为结束条件。
        const auto status = statusOf(HAL_FDCAN_GetTxEvent(&handle, &event));
        if (status != Status::ok) return status;
    }
    return Status::ok;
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

Status bindTxEventHandler(FDCAN_HandleTypeDef& handle, NativeFdcanEventHandler handler) noexcept {
    return statusOf(HAL_FDCAN_RegisterTxEventFifoCallback(&handle, handler));
}
#endif

} // namespace bsp::platform::st::detail

#endif // BSP_ST_FDCAN_ENABLED
