#include "BSP/platform/ST/common/hal_peripheral.hpp"

#if BSP_ST_SPI_ENABLED

#include <cstdint>
#include "BSP/platform/ST/common/hal_status.hpp"
#include "BSP/platform/ST/common/spi/spi_backend.hpp"

namespace bsp::platform::st::detail {
namespace {

bool validMasterBase(const SPI_HandleTypeDef& h, bool use_dma, spi::FrameSize fs, std::uint16_t count) noexcept {
    if (count == 0u || count > spiMaxFrames(h, use_dma, fs)) return false;
    const auto& init = h.Init;
    if (init.Mode != SPI_MODE_MASTER || init.TIMode != SPI_TIMODE_DISABLE ||
        init.CRCCalculation != SPI_CRCCALCULATION_DISABLE || init.NSS == SPI_NSS_HARD_INPUT) {
        return false;
    }
    const bool halfword = (fs == spi::FrameSize::sixteen_bit);
    return init.DataSize == (halfword ? SPI_DATASIZE_16BIT : SPI_DATASIZE_8BIT);
}

bool validAlignedPtr(const void* p, spi::FrameSize fs) noexcept {
    return p != nullptr &&
           (fs != spi::FrameSize::sixteen_bit || (reinterpret_cast<std::uintptr_t>(p) & 1u) == 0u);
}

bool validTxDirection(const SPI_HandleTypeDef& h) noexcept {
    if (h.Init.Direction == SPI_DIRECTION_2LINES) return true;
#if defined(SPI_DIRECTION_2LINES_TXONLY)
    if (h.Init.Direction == SPI_DIRECTION_2LINES_TXONLY) return true;
#endif
    return false;
}

bool validTx(const SPI_HandleTypeDef& h, bool use_dma, spi::FrameSize fs,
             const void* tx, std::uint16_t count) noexcept {
    return validMasterBase(h, use_dma, fs, count) && validTxDirection(h) && validAlignedPtr(tx, fs);
}

bool validRx(const SPI_HandleTypeDef& h, bool use_dma, spi::FrameSize fs,
             const void* rx, std::uint16_t count) noexcept {
    return validMasterBase(h, use_dma, fs, count) &&
           h.Init.Direction == SPI_DIRECTION_2LINES && validAlignedPtr(rx, fs);
}

bool validExchange(const SPI_HandleTypeDef& h, bool use_dma, spi::FrameSize fs,
                   const void* tx, const void* rx, std::uint16_t count) noexcept {
    return validMasterBase(h, use_dma, fs, count) && h.Init.Direction == SPI_DIRECTION_2LINES &&
           validAlignedPtr(tx, fs) && validAlignedPtr(rx, fs);
}

std::uint8_t* rawTx(const void* tx) noexcept {
    return const_cast<std::uint8_t*>(static_cast<const std::uint8_t*>(tx));
}

std::uint8_t* rawRx(void* rx) noexcept {
    return static_cast<std::uint8_t*>(rx);
}

#if BSP_ST_SPI_DMA_ENABLED
Status finishDma(SPI_HandleTypeDef& handle, HAL_StatusTypeDef hal_st) noexcept {
    const auto st = statusOf(hal_st);
    if (st == Status::error && spiBusy(handle)) (void)HAL_SPI_Abort(&handle);
    return st;
}
#endif

} // namespace

bool spiBusy(SPI_HandleTypeDef& handle) noexcept {
    const auto st = HAL_SPI_GetState(&handle);
    return st != HAL_SPI_STATE_READY && st != HAL_SPI_STATE_RESET;
}

spi::ErrorFlags getError(SPI_HandleTypeDef& handle) noexcept {
    const auto native = HAL_SPI_GetError(&handle);
    auto out = spi::ErrorFlags::none;
    std::uint32_t known = HAL_SPI_ERROR_MODF | HAL_SPI_ERROR_CRC | HAL_SPI_ERROR_OVR | HAL_SPI_ERROR_DMA;
    if ((native & HAL_SPI_ERROR_MODF) != 0U) out |= spi::ErrorFlags::mode_fault;
    if ((native & HAL_SPI_ERROR_CRC) != 0U)  out |= spi::ErrorFlags::crc;
    if ((native & HAL_SPI_ERROR_OVR) != 0U)  out |= spi::ErrorFlags::overrun;
    if ((native & HAL_SPI_ERROR_DMA) != 0U)  out |= spi::ErrorFlags::dma;
#if defined(HAL_SPI_ERROR_FRE)
    known |= HAL_SPI_ERROR_FRE;
    if ((native & HAL_SPI_ERROR_FRE) != 0U)  out |= spi::ErrorFlags::frame_format;
#endif
#if defined(HAL_SPI_ERROR_UDR)
    known |= HAL_SPI_ERROR_UDR;
    if ((native & HAL_SPI_ERROR_UDR) != 0U)  out |= spi::ErrorFlags::underrun;
#endif
#if defined(HAL_SPI_ERROR_ABORT)
    known |= HAL_SPI_ERROR_ABORT;
    if ((native & HAL_SPI_ERROR_ABORT) != 0U) out |= spi::ErrorFlags::abort;
#endif
    if ((native & ~known) != 0U) out |= spi::ErrorFlags::other;
    return out;
}

Status transmitBlocking(SPI_HandleTypeDef& handle, spi::FrameSize frame_size,
                        const void* tx, std::uint16_t count, std::uint32_t timeout) noexcept {
    if (!validTx(handle, false, frame_size, tx, count)) return Status::error;
    return statusOf(HAL_SPI_Transmit(&handle, rawTx(tx), count, timeout));
}

Status receiveBlocking(SPI_HandleTypeDef& handle, spi::FrameSize frame_size,
                       void* rx, std::uint16_t count, std::uint32_t timeout) noexcept {
    if (!validRx(handle, false, frame_size, rx, count)) return Status::error;
    return statusOf(HAL_SPI_Receive(&handle, rawRx(rx), count, timeout));
}

Status exchangeBlocking(SPI_HandleTypeDef& handle, spi::FrameSize frame_size,
                        const void* tx, void* rx, std::uint16_t count, std::uint32_t timeout) noexcept {
    if (!validExchange(handle, false, frame_size, tx, rx, count)) return Status::error;
    return statusOf(HAL_SPI_TransmitReceive(&handle, rawTx(tx), rawRx(rx), count, timeout));
}

Status transmitIT(SPI_HandleTypeDef& handle, spi::FrameSize frame_size,
                  const void* tx, std::uint16_t count) noexcept {
    if (!validTx(handle, false, frame_size, tx, count)) return Status::error;
    return statusOf(HAL_SPI_Transmit_IT(&handle, rawTx(tx), count));
}

Status receiveIT(SPI_HandleTypeDef& handle, spi::FrameSize frame_size,
                 void* rx, std::uint16_t count) noexcept {
    if (!validRx(handle, false, frame_size, rx, count)) return Status::error;
    return statusOf(HAL_SPI_Receive_IT(&handle, rawRx(rx), count));
}

Status exchangeIT(SPI_HandleTypeDef& handle, spi::FrameSize frame_size,
                  const void* tx, void* rx, std::uint16_t count) noexcept {
    if (!validExchange(handle, false, frame_size, tx, rx, count)) return Status::error;
    return statusOf(HAL_SPI_TransmitReceive_IT(&handle, rawTx(tx), rawRx(rx), count));
}

#if BSP_ST_SPI_DMA_ENABLED
Status transmitDMA(SPI_HandleTypeDef& handle, spi::FrameSize frame_size,
                   const void* tx, std::uint16_t count) noexcept {
    if (!validTx(handle, true, frame_size, tx, count) || !dmaNormalSupported(handle.hdmatx)) return Status::error;
    return finishDma(handle, HAL_SPI_Transmit_DMA(&handle, rawTx(tx), count));
}

Status receiveDMA(SPI_HandleTypeDef& handle, spi::FrameSize frame_size,
                  void* rx, std::uint16_t count) noexcept {
    const bool ok_tx = kSpiAutonomousRxDma || dmaNormalSupported(handle.hdmatx);
    if (!validRx(handle, true, frame_size, rx, count) || !ok_tx || !dmaNormalSupported(handle.hdmarx)) return Status::error;
    return finishDma(handle, HAL_SPI_Receive_DMA(&handle, rawRx(rx), count));
}

Status exchangeDMA(SPI_HandleTypeDef& handle, spi::FrameSize frame_size,
                   const void* tx, void* rx, std::uint16_t count) noexcept {
    if (!validExchange(handle, true, frame_size, tx, rx, count) ||
        !dmaNormalSupported(handle.hdmatx) || !dmaNormalSupported(handle.hdmarx)) return Status::error;
    return finishDma(handle, HAL_SPI_TransmitReceive_DMA(&handle, rawTx(tx), rawRx(rx), count));
}
#endif

Status abort(SPI_HandleTypeDef& handle) noexcept {
    return statusOf(HAL_SPI_Abort(&handle));
}

#if USE_HAL_SPI_REGISTER_CALLBACKS == 1
Status bindCompleteHandler(SPI_HandleTypeDef& handle, NativeSpiHandler handler) noexcept {
    if (HAL_SPI_RegisterCallback(&handle, HAL_SPI_TX_COMPLETE_CB_ID, handler) != HAL_OK ||
        HAL_SPI_RegisterCallback(&handle, HAL_SPI_RX_COMPLETE_CB_ID, handler) != HAL_OK ||
        HAL_SPI_RegisterCallback(&handle, HAL_SPI_TX_RX_COMPLETE_CB_ID, handler) != HAL_OK) {
        return Status::error;
    }
    return Status::ok;
}

Status bindErrorHandler(SPI_HandleTypeDef& handle, NativeSpiHandler handler) noexcept {
    return statusOf(HAL_SPI_RegisterCallback(&handle, HAL_SPI_ERROR_CB_ID, handler));
}
#endif

} // namespace bsp::platform::st::detail

#endif // BSP_ST_SPI_ENABLED
