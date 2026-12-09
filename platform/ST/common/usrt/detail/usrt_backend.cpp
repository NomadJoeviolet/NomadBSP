#include "BSP/platform/ST/common/hal_peripheral.hpp"

#if BSP_ST_USRT_ENABLED

#include <cstdint>
#include "BSP/platform/ST/common/hal_status.hpp"
#include "BSP/platform/ST/common/usrt/usrt_backend.hpp"

namespace bsp::platform::st::detail {
namespace {

bool validSynchronousMaster([[maybe_unused]] const USART_HandleTypeDef& h) noexcept {
#if defined(USART_SLAVEMODE_ENABLE)
    if (h.SlaveMode != USART_SLAVEMODE_DISABLE) return false;
#endif
    return true;
}

// HAL 在无校验 9 位模式下按 uint16_t* 强转缓冲区；本接口仅接纳单字节宽度传输。
bool byteTransfer(const USART_HandleTypeDef& h, std::uint16_t size) noexcept {
    return validSynchronousMaster(h) && size != 0u &&
           !(h.Init.WordLength == USART_WORDLENGTH_9B && h.Init.Parity == USART_PARITY_NONE);
}

// 同步主机必须开启发送器（TE=1）才能在 CK 引脚产生移位时钟；接收与全双工交换均须开启 TX_RX。
bool validTx(const USART_HandleTypeDef& h, const std::uint8_t* tx, std::uint16_t size) noexcept {
    return byteTransfer(h, size) && tx != nullptr &&
           (h.Init.Mode == USART_MODE_TX || h.Init.Mode == USART_MODE_TX_RX);
}

bool validRx(const USART_HandleTypeDef& h, const std::uint8_t* rx, std::uint16_t size) noexcept {
    return byteTransfer(h, size) && rx != nullptr && h.Init.Mode == USART_MODE_TX_RX;
}

bool validExchange(const USART_HandleTypeDef& h, const std::uint8_t* tx,
                   const std::uint8_t* rx, std::uint16_t size) noexcept {
    return byteTransfer(h, size) && tx != nullptr && rx != nullptr && h.Init.Mode == USART_MODE_TX_RX;
}

} // namespace

Status readConfig(const USART_HandleTypeDef& handle, usrt::Config& config) noexcept {
    if (handle.Instance == nullptr || handle.State == HAL_USART_STATE_RESET || !byteTransfer(handle, 1u)) {
        return Status::error;
    }
    const auto& init = handle.Init;
    if ((init.CLKPolarity != USART_POLARITY_LOW && init.CLKPolarity != USART_POLARITY_HIGH) ||
        (init.CLKPhase != USART_PHASE_1EDGE && init.CLKPhase != USART_PHASE_2EDGE)) {
        return Status::error;
    }

    config = usrt::Config{
        .baud_rate = init.BaudRate,
        .clock_polarity = (init.CLKPolarity == USART_POLARITY_HIGH)
            ? usrt::ClockPolarity::high : usrt::ClockPolarity::low,
        .clock_phase = (init.CLKPhase == USART_PHASE_2EDGE)
            ? usrt::ClockPhase::second_edge : usrt::ClockPhase::first_edge,
    };
    return Status::ok;
}

Status writeConfig(USART_HandleTypeDef& handle, const usrt::Config& config) noexcept {
    if (handle.Instance == nullptr || handle.State == HAL_USART_STATE_RESET ||
        !validSynchronousMaster(handle) || config.baud_rate == 0U) {
        return Status::error;
    }
    if (usrtBusy(handle)) return Status::busy;
    if ((config.clock_polarity != usrt::ClockPolarity::low && config.clock_polarity != usrt::ClockPolarity::high) ||
        (config.clock_phase != usrt::ClockPhase::first_edge && config.clock_phase != usrt::ClockPhase::second_edge)) {
        return Status::error;
    }

    const auto prev = handle.Init;
    handle.Init.BaudRate = config.baud_rate;
    handle.Init.CLKPolarity = (config.clock_polarity == usrt::ClockPolarity::high)
        ? USART_POLARITY_HIGH : USART_POLARITY_LOW;
    handle.Init.CLKPhase = (config.clock_phase == usrt::ClockPhase::second_edge)
        ? USART_PHASE_2EDGE : USART_PHASE_1EDGE;
    if (HAL_USART_Init(&handle) != HAL_OK) {
        handle.Init = prev;
        (void)HAL_USART_Init(&handle);
        return Status::error;
    }
    return Status::ok;
}

bool usrtBusy(USART_HandleTypeDef& handle) noexcept {
    const auto st = HAL_USART_GetState(&handle);
    return st != HAL_USART_STATE_READY && st != HAL_USART_STATE_RESET;
}

usrt::ErrorFlags getError(USART_HandleTypeDef& handle) noexcept {
    const auto native = HAL_USART_GetError(&handle);
    auto out = usrt::ErrorFlags::none;
    std::uint32_t known = HAL_USART_ERROR_PE | HAL_USART_ERROR_NE | HAL_USART_ERROR_FE | HAL_USART_ERROR_ORE;
    if ((native & HAL_USART_ERROR_PE) != 0U)  out |= usrt::ErrorFlags::parity;
    if ((native & HAL_USART_ERROR_NE) != 0U)  out |= usrt::ErrorFlags::noise;
    if ((native & HAL_USART_ERROR_FE) != 0U)  out |= usrt::ErrorFlags::framing;
    if ((native & HAL_USART_ERROR_ORE) != 0U) out |= usrt::ErrorFlags::overrun;
#if defined(HAL_USART_ERROR_UDR)
    known |= HAL_USART_ERROR_UDR;
    if ((native & HAL_USART_ERROR_UDR) != 0U) out |= usrt::ErrorFlags::underrun;
#endif
#if defined(HAL_USART_ERROR_DMA)
    known |= HAL_USART_ERROR_DMA;
    if ((native & HAL_USART_ERROR_DMA) != 0U) out |= usrt::ErrorFlags::dma;
#endif
    if ((native & ~known) != 0U) out |= usrt::ErrorFlags::other;
    return out;
}

Status transmitBlocking(USART_HandleTypeDef& handle, const std::uint8_t* tx,
                        std::uint16_t size, std::uint32_t timeout) noexcept {
    if (!validTx(handle, tx, size)) return Status::error;
    return statusOf(HAL_USART_Transmit(&handle, const_cast<std::uint8_t*>(tx), size, timeout));
}

Status receiveBlocking(USART_HandleTypeDef& handle, std::uint8_t* rx,
                       std::uint16_t size, std::uint32_t timeout) noexcept {
    if (!validRx(handle, rx, size)) return Status::error;
    return statusOf(HAL_USART_Receive(&handle, rx, size, timeout));
}

Status exchangeBlocking(USART_HandleTypeDef& handle, const std::uint8_t* tx, std::uint8_t* rx,
                        std::uint16_t size, std::uint32_t timeout) noexcept {
    if (!validExchange(handle, tx, rx, size)) return Status::error;
    return statusOf(HAL_USART_TransmitReceive(&handle, const_cast<std::uint8_t*>(tx), rx, size, timeout));
}

Status transmitIT(USART_HandleTypeDef& handle, const std::uint8_t* tx, std::uint16_t size) noexcept {
    if (!validTx(handle, tx, size)) return Status::error;
    return statusOf(HAL_USART_Transmit_IT(&handle, const_cast<std::uint8_t*>(tx), size));
}

Status receiveIT(USART_HandleTypeDef& handle, std::uint8_t* rx, std::uint16_t size) noexcept {
    if (!validRx(handle, rx, size)) return Status::error;
    return statusOf(HAL_USART_Receive_IT(&handle, rx, size));
}

Status exchangeIT(USART_HandleTypeDef& handle, const std::uint8_t* tx,
                  std::uint8_t* rx, std::uint16_t size) noexcept {
    if (!validExchange(handle, tx, rx, size)) return Status::error;
    return statusOf(HAL_USART_TransmitReceive_IT(&handle, const_cast<std::uint8_t*>(tx), rx, size));
}

#if BSP_ST_USRT_DMA_ENABLED
Status transmitDMA(USART_HandleTypeDef& handle, const std::uint8_t* tx, std::uint16_t size) noexcept {
    if (!validTx(handle, tx, size) || !dmaNormalSupported(handle.hdmatx)) return Status::error;
    return statusOf(HAL_USART_Transmit_DMA(&handle, const_cast<std::uint8_t*>(tx), size));
}

Status receiveDMA(USART_HandleTypeDef& handle, std::uint8_t* rx, std::uint16_t size) noexcept {
    // ST 全系列 HAL_USART_Receive_DMA 均需 hdmatx 发送哑元字节产生 CK 时钟。
    if (!validRx(handle, rx, size) || !dmaNormalSupported(handle.hdmatx) || !dmaNormalSupported(handle.hdmarx))
        return Status::error;
    return statusOf(HAL_USART_Receive_DMA(&handle, rx, size));
}

Status exchangeDMA(USART_HandleTypeDef& handle, const std::uint8_t* tx,
                   std::uint8_t* rx, std::uint16_t size) noexcept {
    if (!validExchange(handle, tx, rx, size) || !dmaNormalSupported(handle.hdmatx) || !dmaNormalSupported(handle.hdmarx))
        return Status::error;
    return statusOf(HAL_USART_TransmitReceive_DMA(&handle, const_cast<std::uint8_t*>(tx), rx, size));
}
#endif

Status abort(USART_HandleTypeDef& handle) noexcept {
    return statusOf(HAL_USART_Abort(&handle));
}

#if USE_HAL_USART_REGISTER_CALLBACKS == 1
Status bindCompleteHandler(USART_HandleTypeDef& handle, NativeUsrtHandler handler) noexcept {
    if (HAL_USART_RegisterCallback(&handle, HAL_USART_TX_COMPLETE_CB_ID, handler) != HAL_OK ||
        HAL_USART_RegisterCallback(&handle, HAL_USART_RX_COMPLETE_CB_ID, handler) != HAL_OK ||
        HAL_USART_RegisterCallback(&handle, HAL_USART_TX_RX_COMPLETE_CB_ID, handler) != HAL_OK) {
        return Status::error;
    }
    return Status::ok;
}

Status bindErrorHandler(USART_HandleTypeDef& handle, NativeUsrtHandler handler) noexcept {
    return statusOf(HAL_USART_RegisterCallback(&handle, HAL_USART_ERROR_CB_ID, handler));
}
#endif

} // namespace bsp::platform::st::detail

#endif // BSP_ST_USRT_ENABLED
