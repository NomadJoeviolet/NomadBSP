#include "BSP/platform/ST/common/hal_peripheral.hpp"

#if BSP_ST_UART_ENABLED

#include "BSP/platform/ST/common/hal_status.hpp"
#include "BSP/platform/ST/common/uart/uart_backend.hpp"

namespace bsp::platform::st::detail {
namespace {

// HAL 在无校验 9 位模式下按 uint16_t 访问缓冲区；本接口只接纳字节传输。
bool byteTransfer(const UART_HandleTypeDef& handle, const void* data, std::uint16_t size) noexcept {
    return data != nullptr && size != 0 &&
        !(handle.Init.WordLength == UART_WORDLENGTH_9B && handle.Init.Parity == UART_PARITY_NONE);
}

} // namespace

Status readConfig(const UART_HandleTypeDef& handle, uart::Config& config) noexcept {
    const auto& init = handle.Init;
    uart::Config result{};
    result.baud_rate = init.BaudRate;
    switch (init.WordLength) {
#if defined(UART_WORDLENGTH_7B)
    case UART_WORDLENGTH_7B: result.data_bits = 7; break;
#endif
    case UART_WORDLENGTH_8B: result.data_bits = 8; break;
    case UART_WORDLENGTH_9B: result.data_bits = 9; break;
    default: return Status::error;
    }
    switch (init.Parity) {
    case UART_PARITY_NONE: result.parity = uart::Parity::none; break;
    case UART_PARITY_EVEN: result.parity = uart::Parity::even; --result.data_bits; break;
    case UART_PARITY_ODD: result.parity = uart::Parity::odd; --result.data_bits; break;
    default: return Status::error;
    }
    switch (init.StopBits) {
#if defined(UART_STOPBITS_0_5)
    case UART_STOPBITS_0_5: result.stop_bits = uart::StopBits::half; break;
#endif
    case UART_STOPBITS_1: result.stop_bits = uart::StopBits::one; break;
#if defined(UART_STOPBITS_1_5)
    case UART_STOPBITS_1_5: result.stop_bits = uart::StopBits::one_and_half; break;
#endif
    case UART_STOPBITS_2: result.stop_bits = uart::StopBits::two; break;
    default: return Status::error;
    }
    switch (init.Mode) {
    case UART_MODE_RX: result.direction = uart::Direction::rx; break;
    case UART_MODE_TX: result.direction = uart::Direction::tx; break;
    case UART_MODE_TX_RX: result.direction = uart::Direction::tx_rx; break;
    default: return Status::error;
    }
    switch (init.HwFlowCtl) {
    case UART_HWCONTROL_NONE: result.flow_control = uart::FlowControl::none; break;
    case UART_HWCONTROL_RTS: result.flow_control = uart::FlowControl::rts; break;
    case UART_HWCONTROL_CTS: result.flow_control = uart::FlowControl::cts; break;
    case UART_HWCONTROL_RTS_CTS: result.flow_control = uart::FlowControl::rts_cts; break;
    default: return Status::error;
    }
    config = result;
    return Status::ok;
}

Status transmitBlocking(UART_HandleTypeDef& handle, const std::uint8_t* data,
                        std::uint16_t size, std::uint32_t timeout) noexcept {
    if (!byteTransfer(handle, data, size)) return Status::error;
    return statusOf(HAL_UART_Transmit(&handle, data, size, timeout));
}

Status receiveBlocking(UART_HandleTypeDef& handle, std::uint8_t* data,
                       std::uint16_t size, std::uint32_t timeout) noexcept {
    if (!byteTransfer(handle, data, size)) return Status::error;
    return statusOf(HAL_UART_Receive(&handle, data, size, timeout));
}

Status transmitIT(UART_HandleTypeDef& handle, const std::uint8_t* data, std::uint16_t size) noexcept {
    if (!byteTransfer(handle, data, size)) return Status::error;
    return statusOf(HAL_UART_Transmit_IT(&handle, data, size));
}

Status receiveIT(UART_HandleTypeDef& handle, std::uint8_t* data, std::uint16_t size) noexcept {
    if (!byteTransfer(handle, data, size)) return Status::error;
    return statusOf(HAL_UART_Receive_IT(&handle, data, size));
}

#if BSP_ST_UART_DMA_ENABLED
Status transmitDMA(UART_HandleTypeDef& handle, const std::uint8_t* data, std::uint16_t size) noexcept {
    if (!byteTransfer(handle, data, size) || !uartDmaSupported(handle.hdmatx, false)) return Status::error;
    return statusOf(HAL_UART_Transmit_DMA(&handle, data, size));
}

Status receiveDMA(UART_HandleTypeDef& handle, std::uint8_t* data, std::uint16_t size) noexcept {
    if (!byteTransfer(handle, data, size) || !uartDmaSupported(handle.hdmarx, true)) return Status::error;
    return statusOf(HAL_UART_Receive_DMA(&handle, data, size));
}
#endif

Status receiveToIdleBlocking(UART_HandleTypeDef& handle, std::uint8_t* data, std::uint16_t size,
                             std::uint16_t& received, std::uint32_t timeout) noexcept {
    received = 0;
    if (!byteTransfer(handle, data, size)) return Status::error;
    return statusOf(HAL_UARTEx_ReceiveToIdle(&handle, data, size, &received, timeout));
}

Status receiveToIdleIT(UART_HandleTypeDef& handle, std::uint8_t* data, std::uint16_t size) noexcept {
    if (!byteTransfer(handle, data, size)) return Status::error;
    return statusOf(HAL_UARTEx_ReceiveToIdle_IT(&handle, data, size));
}

#if BSP_ST_UART_DMA_ENABLED
Status receiveToIdleDMA(UART_HandleTypeDef& handle, std::uint8_t* data, std::uint16_t size) noexcept {
    if (!byteTransfer(handle, data, size) || !uartDmaSupported(handle.hdmarx, true)) return Status::error;
    return statusOf(HAL_UARTEx_ReceiveToIdle_DMA(&handle, data, size));
}
#endif

bool txBusy(UART_HandleTypeDef& handle) noexcept {
    // HAL_UART_GetState 合并收发状态；READY 也含公共位，不能直接与 BUSY_TX 做 AND。
    constexpr auto mask = static_cast<std::uint32_t>(HAL_UART_STATE_BUSY_TX) ^
                          static_cast<std::uint32_t>(HAL_UART_STATE_READY);
    return (static_cast<std::uint32_t>(HAL_UART_GetState(&handle)) & mask) != 0;
}

bool rxBusy(UART_HandleTypeDef& handle) noexcept {
    constexpr auto mask = static_cast<std::uint32_t>(HAL_UART_STATE_BUSY_RX) ^
                          static_cast<std::uint32_t>(HAL_UART_STATE_READY);
    return (static_cast<std::uint32_t>(HAL_UART_GetState(&handle)) & mask) != 0;
}

uart::ErrorFlags getError(UART_HandleTypeDef& handle) noexcept {
    const auto native = HAL_UART_GetError(&handle);
    auto result = uart::ErrorFlags::none;
    constexpr auto known = HAL_UART_ERROR_PE | HAL_UART_ERROR_NE | HAL_UART_ERROR_FE |
                           HAL_UART_ERROR_ORE
#if defined(HAL_UART_ERROR_DMA)
                           | HAL_UART_ERROR_DMA
#endif
#if defined(HAL_UART_ERROR_RTO)
                           | HAL_UART_ERROR_RTO
#endif
                           ;
    if ((native & HAL_UART_ERROR_PE) != 0) result |= uart::ErrorFlags::parity;
    if ((native & HAL_UART_ERROR_NE) != 0) result |= uart::ErrorFlags::noise;
    if ((native & HAL_UART_ERROR_FE) != 0) result |= uart::ErrorFlags::framing;
    if ((native & HAL_UART_ERROR_ORE) != 0) result |= uart::ErrorFlags::overrun;
#if defined(HAL_UART_ERROR_DMA)
    if ((native & HAL_UART_ERROR_DMA) != 0) result |= uart::ErrorFlags::dma;
#endif
#if defined(HAL_UART_ERROR_RTO)
    if ((native & HAL_UART_ERROR_RTO) != 0) result |= uart::ErrorFlags::receiver_timeout;
#endif
    if ((native & ~known) != 0) result |= uart::ErrorFlags::other;
    return result;
}

Status abortTransmit(UART_HandleTypeDef& handle) noexcept {
    return statusOf(HAL_UART_AbortTransmit(&handle));
}

Status abortReceive(UART_HandleTypeDef& handle) noexcept {
    return statusOf(HAL_UART_AbortReceive(&handle));
}

Status abort(UART_HandleTypeDef& handle) noexcept {
    return statusOf(HAL_UART_Abort(&handle));
}

#if USE_HAL_UART_REGISTER_CALLBACKS == 1
Status bindTxCompleteHandler(UART_HandleTypeDef& handle, NativeUartHandler handler) noexcept {
    return statusOf(HAL_UART_RegisterCallback(&handle, HAL_UART_TX_COMPLETE_CB_ID, handler));
}

Status bindErrorHandler(UART_HandleTypeDef& handle, NativeUartHandler handler) noexcept {
    return statusOf(HAL_UART_RegisterCallback(&handle, HAL_UART_ERROR_CB_ID, handler));
}

Status bindRxHandler(UART_HandleTypeDef& handle, bool half,
                     NativeUartHandler handler, NativeUartRxEventHandler event) noexcept {
    const auto id = half ? HAL_UART_RX_HALFCOMPLETE_CB_ID : HAL_UART_RX_COMPLETE_CB_ID;
    const auto status = statusOf(HAL_UART_RegisterCallback(&handle, id, handler));
    if (status != Status::ok) return status;
    return statusOf(HAL_UART_RegisterRxEventCallback(&handle, event));
}

Status bindRxIdleHandler(UART_HandleTypeDef& handle, NativeUartRxEventHandler handler) noexcept {
    return statusOf(HAL_UART_RegisterRxEventCallback(&handle, handler));
}

uart::RxEvent uartRxEvent(UART_HandleTypeDef& handle, std::uint16_t position) noexcept {
    switch (HAL_UARTEx_GetRxEventType(&handle)) {
    case HAL_UART_RXEVENT_HT: return {uart::RxEventType::half, position};
    case HAL_UART_RXEVENT_TC: return {uart::RxEventType::complete, position};
    default: return {uart::RxEventType::idle, position};
    }
}
#endif

} // namespace bsp::platform::st::detail

#endif // BSP_ST_UART_ENABLED
