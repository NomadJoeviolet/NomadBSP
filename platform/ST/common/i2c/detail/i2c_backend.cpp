#include "BSP/platform/ST/common/hal_peripheral.hpp"

#if BSP_ST_I2C_ENABLED

#include "BSP/platform/ST/common/hal_status.hpp"
#include "BSP/platform/ST/common/i2c/i2c_backend.hpp"

namespace bsp::platform::st::detail {
namespace {

Status blockingStatus(I2C_HandleTypeDef& handle, HAL_StatusTypeDef hal_st) noexcept {
    if (hal_st == HAL_ERROR && (HAL_I2C_GetError(&handle) & HAL_I2C_ERROR_TIMEOUT) != 0U)
        return Status::timeout;
    return statusOf(hal_st);
}

bool prepareAddress(const I2C_HandleTypeDef& h, i2c::Address address,
                    i2c::AddressPolicy policy, std::uint16_t& dev) noexcept {
    if (!address.isValid()) return false;
    if (policy == i2c::AddressPolicy::standard_only && address.isReserved7Bit()) return false;
    const bool ten_bit = (h.Init.AddressingMode == I2C_ADDRESSINGMODE_10BIT);
    if ((address.mode == i2c::AddressMode::ten_bit) != ten_bit) return false;
    dev = ten_bit ? address.value : static_cast<std::uint16_t>(address.value << 1u);
    return true;
}

bool prepareRegister(std::uint16_t reg, i2c::RegisterAddressSize reg_size, std::uint16_t& mem_size) noexcept {
    if (reg_size == i2c::RegisterAddressSize::eight_bit) {
        if (reg > 0xFFu) return false;
        mem_size = I2C_MEMADD_SIZE_8BIT;
        return true;
    }
    if (reg_size == i2c::RegisterAddressSize::sixteen_bit) {
        mem_size = I2C_MEMADD_SIZE_16BIT;
        return true;
    }
    return false;
}

bool prepareMemTransfer(const I2C_HandleTypeDef& h, i2c::Address address,
                        std::uint16_t reg, i2c::RegisterAddressSize reg_size,
                        std::uint16_t& dev, std::uint16_t& mem_size) noexcept {
    return prepareAddress(h, address, i2c::AddressPolicy::standard_only, dev) &&
           prepareRegister(reg, reg_size, mem_size);
}

Status startWriteRead(I2C_HandleTypeDef& handle, I2cSeqState& seq, bool use_dma,
                      i2c::Address address, const std::uint8_t* tx, std::uint16_t tx_size,
                      std::uint8_t* rx, std::uint16_t rx_size) noexcept {
    seq.clear();
    std::uint16_t dev{};
    if (tx == nullptr || tx_size == 0u || rx == nullptr || rx_size == 0u ||
        !prepareAddress(handle, address, i2c::AddressPolicy::standard_only, dev)) {
        return Status::error;
    }
    const bool split = kI2cFirstFrame256Workaround && (tx_size == 256u);
    const std::uint16_t first_len = split ? 255u : tx_size;
    const std::uint32_t options = split ? I2C_FIRST_AND_NEXT_FRAME : I2C_FIRST_FRAME;
    seq.tail = split ? (tx + 255u) : nullptr;
    seq.rx = rx;
    seq.rx_size = rx_size;
    seq.dev = dev;
    seq.dma = use_dma;

    Status st = Status::error;
    if (use_dma) {
#if BSP_ST_I2C_DMA_ENABLED
        st = statusOf(HAL_I2C_Master_Seq_Transmit_DMA(&handle, dev, const_cast<std::uint8_t*>(tx), first_len, options));
#endif
    } else {
        st = statusOf(HAL_I2C_Master_Seq_Transmit_IT(&handle, dev, const_cast<std::uint8_t*>(tx), first_len, options));
    }
    if (st != Status::ok) seq.clear();
    return st;
}

template <class Handle>
void clearI2cXferIsr(Handle& h) noexcept {
    if constexpr (requires { h.XferISR = nullptr; }) {
        h.XferISR = nullptr;
    }
}

} // namespace

Status readConfig(const I2C_HandleTypeDef& handle, i2c::Config& config) noexcept {
    if (handle.Instance == nullptr || handle.State == HAL_I2C_STATE_RESET) return Status::error;

    i2c::AddressMode addressing_mode{};
    if (handle.Init.AddressingMode == I2C_ADDRESSINGMODE_7BIT) {
        addressing_mode = i2c::AddressMode::seven_bit;
    } else if (handle.Init.AddressingMode == I2C_ADDRESSINGMODE_10BIT) {
        addressing_mode = i2c::AddressMode::ten_bit;
    } else {
        return Status::error;
    }

    config = i2c::Config{
        .addressing_mode = addressing_mode,
        .clock_hz = readI2cClockHz(handle),
    };
    return Status::ok;
}

Status writeConfig(I2C_HandleTypeDef& handle, const i2c::Config& config) noexcept {
    if (handle.Instance == nullptr || handle.State == HAL_I2C_STATE_RESET) return Status::error;
    if (i2cBusy(handle)) return Status::busy;
    if (config.addressing_mode != i2c::AddressMode::seven_bit &&
        config.addressing_mode != i2c::AddressMode::ten_bit) {
        return Status::error;
    }

    const auto prev = handle.Init;
    if (!applyI2cClockHz(handle, config.clock_hz)) return Status::error;
    handle.Init.AddressingMode = (config.addressing_mode == i2c::AddressMode::ten_bit)
        ? I2C_ADDRESSINGMODE_10BIT : I2C_ADDRESSINGMODE_7BIT;
    if (HAL_I2C_Init(&handle) != HAL_OK) {
        handle.Init = prev;
        return Status::error;
    }
    return Status::ok;
}

bool i2cBusy(I2C_HandleTypeDef& handle) noexcept {
    const auto st = HAL_I2C_GetState(&handle);
    return st != HAL_I2C_STATE_READY && st != HAL_I2C_STATE_RESET;
}

i2c::ErrorFlags getError(I2C_HandleTypeDef& handle) noexcept {
    const auto native = HAL_I2C_GetError(&handle);
    auto out = i2c::ErrorFlags::none;
    constexpr std::uint32_t known =
        HAL_I2C_ERROR_AF | HAL_I2C_ERROR_ARLO | HAL_I2C_ERROR_BERR |
        HAL_I2C_ERROR_OVR | HAL_I2C_ERROR_DMA | HAL_I2C_ERROR_TIMEOUT
#if defined(HAL_I2C_ERROR_DMA_PARAM)
        | HAL_I2C_ERROR_DMA_PARAM
#endif
#if defined(HAL_I2C_ERROR_SIZE)
        | HAL_I2C_ERROR_SIZE
#endif
        ;
    if ((native & HAL_I2C_ERROR_AF) != 0U)        out |= i2c::ErrorFlags::nack;
    if ((native & HAL_I2C_ERROR_ARLO) != 0U)      out |= i2c::ErrorFlags::arbitration_lost;
    if ((native & HAL_I2C_ERROR_BERR) != 0U)      out |= i2c::ErrorFlags::bus_error;
    if ((native & HAL_I2C_ERROR_OVR) != 0U)       out |= i2c::ErrorFlags::overrun;
    if ((native & HAL_I2C_ERROR_DMA) != 0U)       out |= i2c::ErrorFlags::dma;
#if defined(HAL_I2C_ERROR_DMA_PARAM)
    if ((native & HAL_I2C_ERROR_DMA_PARAM) != 0U) out |= i2c::ErrorFlags::dma;
#endif
    if ((native & HAL_I2C_ERROR_TIMEOUT) != 0U)   out |= i2c::ErrorFlags::hardware_timeout;
#if defined(HAL_I2C_ERROR_SIZE)
    if ((native & HAL_I2C_ERROR_SIZE) != 0U)      out |= i2c::ErrorFlags::size_error;
#endif
    if ((native & ~known) != 0U)                  out |= i2c::ErrorFlags::other;
    return out;
}

Status abort(I2C_HandleTypeDef& handle, I2cSeqState& seq) noexcept {
    if (handle.Instance == nullptr) return Status::error;
    seq.clear();

    // 先关闭 I2C 中断源与外设 DMA 请求，再同步终止活跃的 DMA 通道，确保返回后 DMA 绝不会再访问调用者栈缓冲。
#if defined(I2C_IT_ERRI)
    __HAL_I2C_DISABLE_IT(&handle, I2C_IT_ERRI | I2C_IT_TCI | I2C_IT_STOPI |
                                  I2C_IT_NACKI | I2C_IT_ADDRI | I2C_IT_RXI | I2C_IT_TXI);
    CLEAR_BIT(handle.Instance->CR1, I2C_CR1_TXDMAEN | I2C_CR1_RXDMAEN);
#elif defined(I2C_IT_EVT)
    __HAL_I2C_DISABLE_IT(&handle, I2C_IT_EVT | I2C_IT_BUF | I2C_IT_ERR);
    CLEAR_BIT(handle.Instance->CR2, I2C_CR2_DMAEN | I2C_CR2_LAST);
#endif

#if BSP_ST_I2C_DMA_ENABLED
    if (handle.hdmatx != nullptr) {
        handle.hdmatx->XferAbortCallback = nullptr;
        (void)HAL_DMA_Abort(handle.hdmatx);
    }
    if (handle.hdmarx != nullptr) {
        handle.hdmarx->XferAbortCallback = nullptr;
        (void)HAL_DMA_Abort(handle.hdmarx);
    }
#endif

    // 翻转 PE 软件复位外设内部状态机（保留时序和地址配置），避免从机拉死 SCL 时 HAL_I2C_Master_Abort_IT 卡在 ABORT 态。
    __HAL_I2C_DISABLE(&handle);
    (void)READ_REG(handle.Instance->CR1);
    (void)READ_REG(handle.Instance->CR1);
    (void)READ_REG(handle.Instance->CR1);
#if defined(I2C_CR2_NBYTES)
    CLEAR_BIT(handle.Instance->CR2,
              I2C_CR2_SADD | I2C_CR2_HEAD10R | I2C_CR2_NBYTES | I2C_CR2_RELOAD | I2C_CR2_RD_WRN);
#endif
    clearI2cXferIsr(handle);
    __HAL_I2C_ENABLE(&handle);

    handle.pBuffPtr = nullptr;
    handle.XferCount = 0U;
    handle.XferSize = 0U;
    handle.PreviousState = 0U;
    handle.Mode = HAL_I2C_MODE_NONE;
    handle.State = HAL_I2C_STATE_READY;
    __HAL_UNLOCK(&handle);
    return Status::ok;
}

Status probeBlocking(I2C_HandleTypeDef& handle, i2c::Address address,
                     std::uint32_t trials, std::uint32_t timeout) noexcept {
    std::uint16_t dev{};
    if (trials == 0U || !prepareAddress(handle, address, i2c::AddressPolicy::standard_only, dev)) return Status::error;
    return blockingStatus(handle, HAL_I2C_IsDeviceReady(&handle, dev, trials, timeout));
}

Status writeBlocking(I2C_HandleTypeDef& handle, i2c::Address address,
                     const std::uint8_t* tx, std::uint16_t size, std::uint32_t timeout,
                     i2c::AddressPolicy policy) noexcept {
    std::uint16_t dev{};
    if (tx == nullptr || size == 0u || !prepareAddress(handle, address, policy, dev)) return Status::error;
    return blockingStatus(handle, HAL_I2C_Master_Transmit(&handle, dev, const_cast<std::uint8_t*>(tx), size, timeout));
}

Status readBlocking(I2C_HandleTypeDef& handle, i2c::Address address,
                    std::uint8_t* rx, std::uint16_t size, std::uint32_t timeout,
                    i2c::AddressPolicy policy) noexcept {
    std::uint16_t dev{};
    if (rx == nullptr || size == 0u || !prepareAddress(handle, address, policy, dev)) return Status::error;
    return blockingStatus(handle, HAL_I2C_Master_Receive(&handle, dev, rx, size, timeout));
}

Status writeRegisterBlocking(I2C_HandleTypeDef& handle, i2c::Address address,
                             std::uint16_t reg, i2c::RegisterAddressSize reg_size,
                             const std::uint8_t* tx, std::uint16_t size, std::uint32_t timeout) noexcept {
    std::uint16_t dev{}, mem_size{};
    if (!prepareMemTransfer(handle, address, reg, reg_size, dev, mem_size)) return Status::error;
    return blockingStatus(handle, HAL_I2C_Mem_Write(&handle, dev, reg, mem_size, const_cast<std::uint8_t*>(tx), size, timeout));
}

Status readRegisterBlocking(I2C_HandleTypeDef& handle, i2c::Address address,
                            std::uint16_t reg, i2c::RegisterAddressSize reg_size,
                            std::uint8_t* rx, std::uint16_t size, std::uint32_t timeout) noexcept {
    std::uint16_t dev{}, mem_size{};
    if (!prepareMemTransfer(handle, address, reg, reg_size, dev, mem_size)) return Status::error;
    return blockingStatus(handle, HAL_I2C_Mem_Read(&handle, dev, reg, mem_size, rx, size, timeout));
}

Status writeIT(I2C_HandleTypeDef& handle, I2cSeqState& seq, i2c::Address address,
               const std::uint8_t* tx, std::uint16_t size, i2c::AddressPolicy policy) noexcept {
    seq.clear();
    std::uint16_t dev{};
    if (tx == nullptr || size == 0u || !prepareAddress(handle, address, policy, dev)) return Status::error;
    return statusOf(HAL_I2C_Master_Transmit_IT(&handle, dev, const_cast<std::uint8_t*>(tx), size));
}

Status readIT(I2C_HandleTypeDef& handle, I2cSeqState& seq, i2c::Address address,
              std::uint8_t* rx, std::uint16_t size, i2c::AddressPolicy policy) noexcept {
    seq.clear();
    std::uint16_t dev{};
    if (rx == nullptr || size == 0u || !prepareAddress(handle, address, policy, dev)) return Status::error;
    return statusOf(HAL_I2C_Master_Receive_IT(&handle, dev, rx, size));
}

Status writeRegisterIT(I2C_HandleTypeDef& handle, I2cSeqState& seq, i2c::Address address,
                       std::uint16_t reg, i2c::RegisterAddressSize reg_size,
                       const std::uint8_t* tx, std::uint16_t size) noexcept {
    seq.clear();
    std::uint16_t dev{}, mem_size{};
    if (!prepareMemTransfer(handle, address, reg, reg_size, dev, mem_size)) return Status::error;
    return statusOf(HAL_I2C_Mem_Write_IT(&handle, dev, reg, mem_size, const_cast<std::uint8_t*>(tx), size));
}

Status readRegisterIT(I2C_HandleTypeDef& handle, I2cSeqState& seq, i2c::Address address,
                      std::uint16_t reg, i2c::RegisterAddressSize reg_size,
                      std::uint8_t* rx, std::uint16_t size) noexcept {
    seq.clear();
    std::uint16_t dev{}, mem_size{};
    if (!prepareMemTransfer(handle, address, reg, reg_size, dev, mem_size)) return Status::error;
    return statusOf(HAL_I2C_Mem_Read_IT(&handle, dev, reg, mem_size, rx, size));
}

Status writeReadIT(I2C_HandleTypeDef& handle, I2cSeqState& seq, i2c::Address address,
                   const std::uint8_t* tx, std::uint16_t tx_size,
                   std::uint8_t* rx, std::uint16_t rx_size) noexcept {
    return startWriteRead(handle, seq, false, address, tx, tx_size, rx, rx_size);
}

#if BSP_ST_I2C_DMA_ENABLED
Status writeDMA(I2C_HandleTypeDef& handle, I2cSeqState& seq, i2c::Address address,
                const std::uint8_t* tx, std::uint16_t size, i2c::AddressPolicy policy) noexcept {
    seq.clear();
    std::uint16_t dev{};
    if (tx == nullptr || size == 0u || !dmaNormalSupported(handle.hdmatx) ||
        !prepareAddress(handle, address, policy, dev)) return Status::error;
    return statusOf(HAL_I2C_Master_Transmit_DMA(&handle, dev, const_cast<std::uint8_t*>(tx), size));
}

Status readDMA(I2C_HandleTypeDef& handle, I2cSeqState& seq, i2c::Address address,
               std::uint8_t* rx, std::uint16_t size, i2c::AddressPolicy policy) noexcept {
    seq.clear();
    std::uint16_t dev{};
    if (rx == nullptr || size == 0u || !dmaNormalSupported(handle.hdmarx) ||
        !prepareAddress(handle, address, policy, dev)) return Status::error;
    return statusOf(HAL_I2C_Master_Receive_DMA(&handle, dev, rx, size));
}

Status writeRegisterDMA(I2C_HandleTypeDef& handle, I2cSeqState& seq, i2c::Address address,
                        std::uint16_t reg, i2c::RegisterAddressSize reg_size,
                        const std::uint8_t* tx, std::uint16_t size) noexcept {
    seq.clear();
    std::uint16_t dev{}, mem_size{};
    if (!prepareMemTransfer(handle, address, reg, reg_size, dev, mem_size) ||
        !dmaNormalSupported(handle.hdmatx)) return Status::error;
    return statusOf(HAL_I2C_Mem_Write_DMA(&handle, dev, reg, mem_size, const_cast<std::uint8_t*>(tx), size));
}

Status readRegisterDMA(I2C_HandleTypeDef& handle, I2cSeqState& seq, i2c::Address address,
                       std::uint16_t reg, i2c::RegisterAddressSize reg_size,
                       std::uint8_t* rx, std::uint16_t size) noexcept {
    seq.clear();
    std::uint16_t dev{}, mem_size{};
    if (!prepareMemTransfer(handle, address, reg, reg_size, dev, mem_size) ||
        !dmaNormalSupported(handle.hdmarx)) return Status::error;
    return statusOf(HAL_I2C_Mem_Read_DMA(&handle, dev, reg, mem_size, rx, size));
}

Status writeReadDMA(I2C_HandleTypeDef& handle, I2cSeqState& seq, i2c::Address address,
                    const std::uint8_t* tx, std::uint16_t tx_size,
                    std::uint8_t* rx, std::uint16_t rx_size) noexcept {
    if (!dmaNormalSupported(handle.hdmatx) || !dmaNormalSupported(handle.hdmarx)) return Status::error;
    return startWriteRead(handle, seq, true, address, tx, tx_size, rx, rx_size);
}
#endif

#if USE_HAL_I2C_REGISTER_CALLBACKS == 1
Status bindCompleteHandlers(I2C_HandleTypeDef& handle, NativeI2cHandler master_tx, NativeI2cHandler other) noexcept {
    if (HAL_I2C_RegisterCallback(&handle, HAL_I2C_MASTER_TX_COMPLETE_CB_ID, master_tx) != HAL_OK ||
        HAL_I2C_RegisterCallback(&handle, HAL_I2C_MASTER_RX_COMPLETE_CB_ID, other) != HAL_OK ||
        HAL_I2C_RegisterCallback(&handle, HAL_I2C_MEM_TX_COMPLETE_CB_ID, other) != HAL_OK ||
        HAL_I2C_RegisterCallback(&handle, HAL_I2C_MEM_RX_COMPLETE_CB_ID, other) != HAL_OK) {
        return Status::error;
    }
    return Status::ok;
}

Status bindErrorHandler(I2C_HandleTypeDef& handle, NativeI2cHandler handler) noexcept {
    return statusOf(HAL_I2C_RegisterCallback(&handle, HAL_I2C_ERROR_CB_ID, handler));
}

void handleMasterTxComplete(I2C_HandleTypeDef& handle, I2cSeqState& seq,
                            i2c::Handler on_complete, i2c::ErrorHandler on_error) noexcept {
    if (seq.tail != nullptr) {
        const auto* tail = seq.tail;
        seq.tail = nullptr;
        Status st = Status::error;
        if (seq.dma) {
#if BSP_ST_I2C_DMA_ENABLED
            st = statusOf(HAL_I2C_Master_Seq_Transmit_DMA(&handle, seq.dev, const_cast<std::uint8_t*>(tail), 1u, I2C_LAST_FRAME_NO_STOP));
#endif
        } else {
            st = statusOf(HAL_I2C_Master_Seq_Transmit_IT(&handle, seq.dev, const_cast<std::uint8_t*>(tail), 1u, I2C_LAST_FRAME_NO_STOP));
        }
        if (st != Status::ok) {
            seq.clear();
            if (on_error != nullptr) {
                const auto errs = getError(handle);
                on_error(errs != i2c::ErrorFlags::none ? errs : i2c::ErrorFlags::other);
            }
        }
        return;
    }

    if (seq.rx != nullptr) {
        const auto dev = seq.dev;
        auto* rx = seq.rx;
        const auto rx_size = seq.rx_size;
        const bool use_dma = seq.dma;
        seq.clear();
        Status st = Status::error;
        if (use_dma) {
#if BSP_ST_I2C_DMA_ENABLED
            st = statusOf(HAL_I2C_Master_Seq_Receive_DMA(&handle, dev, rx, rx_size, I2C_LAST_FRAME));
#endif
        } else {
            st = statusOf(HAL_I2C_Master_Seq_Receive_IT(&handle, dev, rx, rx_size, I2C_LAST_FRAME));
        }
        if (st != Status::ok && on_error != nullptr) {
            const auto errs = getError(handle);
            on_error(errs != i2c::ErrorFlags::none ? errs : i2c::ErrorFlags::other);
        }
        return;
    }

    if (on_complete != nullptr) on_complete();
}
#endif

} // namespace bsp::platform::st::detail

#endif // BSP_ST_I2C_ENABLED
