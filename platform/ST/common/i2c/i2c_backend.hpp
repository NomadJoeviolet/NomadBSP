#pragma once

#include <concepts>
#include <cstddef>
#include <cstdint>
#include "BSP/interface/peripheral/backend.hpp"
#include "BSP/interface/peripheral/i2c/types.hpp"
#include "BSP/interface/types.hpp"
#include "BSP/platform/ST/common/hal_peripheral.hpp"
#include "BSP/platform/platform.hpp"

#if BSP_ST_I2C_ENABLED

#include "BSP/platform/ST/common/hal_dma.hpp"
#include "BSP/platform/ST/common/i2c/detail/i2c_platform.hpp"
#include "BSP/platform/ST/common/i2c/detail/i2c_instances.hpp"

namespace bsp::platform::st::detail {

struct I2cSeqState {
    const std::uint8_t* tail{};
    std::uint8_t* rx{};
    std::uint16_t rx_size{};
    std::uint16_t dev{};
    bool dma{};

    void clear() noexcept {
        tail = nullptr;
        rx = nullptr;
        rx_size = 0u;
        dev = 0u;
        dma = false;
    }
};

Status readConfig(const I2C_HandleTypeDef& handle, i2c::Config& config) noexcept;
Status writeConfig(I2C_HandleTypeDef& handle, const i2c::Config& config) noexcept;
bool i2cBusy(I2C_HandleTypeDef& handle) noexcept;
i2c::ErrorFlags getError(I2C_HandleTypeDef& handle) noexcept;
Status abort(I2C_HandleTypeDef& handle, I2cSeqState& seq) noexcept;
Status probeBlocking(I2C_HandleTypeDef& handle, i2c::Address address, std::uint32_t trials, std::uint32_t timeout) noexcept;

Status writeBlocking(I2C_HandleTypeDef& handle, i2c::Address address,
                     const std::uint8_t* tx, std::uint16_t size, std::uint32_t timeout, i2c::AddressPolicy policy) noexcept;
Status readBlocking(I2C_HandleTypeDef& handle, i2c::Address address,
                    std::uint8_t* rx, std::uint16_t size, std::uint32_t timeout, i2c::AddressPolicy policy) noexcept;
Status writeRegisterBlocking(I2C_HandleTypeDef& handle, i2c::Address address,
                             std::uint16_t reg, i2c::RegisterAddressSize reg_size,
                             const std::uint8_t* tx, std::uint16_t size, std::uint32_t timeout) noexcept;
Status readRegisterBlocking(I2C_HandleTypeDef& handle, i2c::Address address,
                            std::uint16_t reg, i2c::RegisterAddressSize reg_size,
                            std::uint8_t* rx, std::uint16_t size, std::uint32_t timeout) noexcept;

Status writeIT(I2C_HandleTypeDef& handle, I2cSeqState& seq, i2c::Address address,
               const std::uint8_t* tx, std::uint16_t size, i2c::AddressPolicy policy) noexcept;
Status readIT(I2C_HandleTypeDef& handle, I2cSeqState& seq, i2c::Address address,
              std::uint8_t* rx, std::uint16_t size, i2c::AddressPolicy policy) noexcept;
Status writeRegisterIT(I2C_HandleTypeDef& handle, I2cSeqState& seq, i2c::Address address,
                       std::uint16_t reg, i2c::RegisterAddressSize reg_size,
                       const std::uint8_t* tx, std::uint16_t size) noexcept;
Status readRegisterIT(I2C_HandleTypeDef& handle, I2cSeqState& seq, i2c::Address address,
                      std::uint16_t reg, i2c::RegisterAddressSize reg_size,
                      std::uint8_t* rx, std::uint16_t size) noexcept;
Status writeReadIT(I2C_HandleTypeDef& handle, I2cSeqState& seq, i2c::Address address,
                   const std::uint8_t* tx, std::uint16_t tx_size,
                   std::uint8_t* rx, std::uint16_t rx_size) noexcept;

Status writeDMA(I2C_HandleTypeDef& handle, I2cSeqState& seq, i2c::Address address,
                const std::uint8_t* tx, std::uint16_t size, i2c::AddressPolicy policy) noexcept;
Status readDMA(I2C_HandleTypeDef& handle, I2cSeqState& seq, i2c::Address address,
               std::uint8_t* rx, std::uint16_t size, i2c::AddressPolicy policy) noexcept;
Status writeRegisterDMA(I2C_HandleTypeDef& handle, I2cSeqState& seq, i2c::Address address,
                        std::uint16_t reg, i2c::RegisterAddressSize reg_size,
                        const std::uint8_t* tx, std::uint16_t size) noexcept;
Status readRegisterDMA(I2C_HandleTypeDef& handle, I2cSeqState& seq, i2c::Address address,
                       std::uint16_t reg, i2c::RegisterAddressSize reg_size,
                       std::uint8_t* rx, std::uint16_t size) noexcept;
Status writeReadDMA(I2C_HandleTypeDef& handle, I2cSeqState& seq, i2c::Address address,
                    const std::uint8_t* tx, std::uint16_t tx_size,
                    std::uint8_t* rx, std::uint16_t rx_size) noexcept;

using NativeI2cHandler = void (*)(I2C_HandleTypeDef*);
Status bindCompleteHandlers(I2C_HandleTypeDef& handle, NativeI2cHandler master_tx, NativeI2cHandler other) noexcept;
Status bindErrorHandler(I2C_HandleTypeDef& handle, NativeI2cHandler handler) noexcept;
void handleMasterTxComplete(I2C_HandleTypeDef& handle, I2cSeqState& seq,
                            i2c::Handler on_complete, i2c::ErrorHandler on_error) noexcept;

} // namespace bsp::platform::st::detail

namespace bsp {

template <class SeriesT, std::size_t PhysicalId>
struct Backend<platform::Stm32Hal, SeriesT, Peripheral::I2c, PhysicalId> {
    static_assert(std::same_as<SeriesT, platform::st::detail::ActiveSeries>,
                  "Backend series must match the selected STM32 HAL");
    static_assert(platform::st::detail::isI2cInstance(PhysicalId),
                  "I2C instance is not available in this build");

    static constexpr Peripheral peripheral = Peripheral::I2c;
    static constexpr PhysicalResourceKey physical_resource{PhysicalController::I2c, PhysicalId};
    static constexpr bool interrupt_supported = (USE_HAL_I2C_REGISTER_CALLBACKS == 1);
    static constexpr bool dma_supported = interrupt_supported && (BSP_ST_I2C_DMA_ENABLED == 1);

    using Status = bsp::Status;
    using Configuration = i2c::Config;
    using Handler = i2c::Handler;
    using ErrorHandler = i2c::ErrorHandler;
    static constexpr std::size_t max_transfer_size = 65535;

    Backend() = delete;

    [[nodiscard]] static Status readConfig(Configuration& config) noexcept {
        return platform::st::detail::readConfig(nativeHandle(), config);
    }
    [[nodiscard]] static Status writeConfig(const Configuration& config) noexcept {
        return platform::st::detail::writeConfig(nativeHandle(), config);
    }
    [[nodiscard]] static bool busy() noexcept { return platform::st::detail::i2cBusy(nativeHandle()); }
    [[nodiscard]] static i2c::ErrorFlags getError() noexcept { return platform::st::detail::getError(nativeHandle()); }
    [[nodiscard]] static Status abort() noexcept { return platform::st::detail::abort(nativeHandle(), seq_); }

    [[nodiscard]] static Status probeBlocking(i2c::Address address, std::uint32_t trials, std::uint32_t timeout) noexcept {
        return platform::st::detail::probeBlocking(nativeHandle(), address, trials, timeout);
    }
    [[nodiscard]] static Status writeBlocking(i2c::Address address, const std::uint8_t* tx, std::uint16_t size,
                                              std::uint32_t timeout,
                                              i2c::AddressPolicy policy = i2c::AddressPolicy::standard_only) noexcept {
        return platform::st::detail::writeBlocking(nativeHandle(), address, tx, size, timeout, policy);
    }
    [[nodiscard]] static Status readBlocking(i2c::Address address, std::uint8_t* rx, std::uint16_t size,
                                             std::uint32_t timeout,
                                             i2c::AddressPolicy policy = i2c::AddressPolicy::standard_only) noexcept {
        return platform::st::detail::readBlocking(nativeHandle(), address, rx, size, timeout, policy);
    }
    [[nodiscard]] static Status writeRegisterBlocking(i2c::Address address, std::uint16_t reg,
                                                      i2c::RegisterAddressSize reg_size,
                                                      const std::uint8_t* tx, std::uint16_t size,
                                                      std::uint32_t timeout) noexcept {
        return platform::st::detail::writeRegisterBlocking(nativeHandle(), address, reg, reg_size, tx, size, timeout);
    }
    [[nodiscard]] static Status readRegisterBlocking(i2c::Address address, std::uint16_t reg,
                                                     i2c::RegisterAddressSize reg_size,
                                                     std::uint8_t* rx, std::uint16_t size,
                                                     std::uint32_t timeout) noexcept {
        return platform::st::detail::readRegisterBlocking(nativeHandle(), address, reg, reg_size, rx, size, timeout);
    }

    [[nodiscard]] static Status writeIT(i2c::Address address, const std::uint8_t* tx, std::uint16_t size,
                                        i2c::AddressPolicy policy = i2c::AddressPolicy::standard_only) noexcept
        requires interrupt_supported {
        return platform::st::detail::writeIT(nativeHandle(), seq_, address, tx, size, policy);
    }
    [[nodiscard]] static Status readIT(i2c::Address address, std::uint8_t* rx, std::uint16_t size,
                                       i2c::AddressPolicy policy = i2c::AddressPolicy::standard_only) noexcept
        requires interrupt_supported {
        return platform::st::detail::readIT(nativeHandle(), seq_, address, rx, size, policy);
    }
    [[nodiscard]] static Status writeRegisterIT(i2c::Address address, std::uint16_t reg,
                                                i2c::RegisterAddressSize reg_size,
                                                const std::uint8_t* tx, std::uint16_t size) noexcept
        requires interrupt_supported {
        return platform::st::detail::writeRegisterIT(nativeHandle(), seq_, address, reg, reg_size, tx, size);
    }
    [[nodiscard]] static Status readRegisterIT(i2c::Address address, std::uint16_t reg,
                                               i2c::RegisterAddressSize reg_size,
                                               std::uint8_t* rx, std::uint16_t size) noexcept
        requires interrupt_supported {
        return platform::st::detail::readRegisterIT(nativeHandle(), seq_, address, reg, reg_size, rx, size);
    }
    [[nodiscard]] static Status writeReadIT(i2c::Address address, const std::uint8_t* tx, std::uint16_t tx_size,
                                            std::uint8_t* rx, std::uint16_t rx_size) noexcept
        requires interrupt_supported {
        return platform::st::detail::writeReadIT(nativeHandle(), seq_, address, tx, tx_size, rx, rx_size);
    }

    [[nodiscard]] static Status writeDMA(i2c::Address address, const std::uint8_t* tx, std::uint16_t size,
                                         i2c::AddressPolicy policy = i2c::AddressPolicy::standard_only) noexcept
        requires dma_supported {
        return platform::st::detail::writeDMA(nativeHandle(), seq_, address, tx, size, policy);
    }
    [[nodiscard]] static Status readDMA(i2c::Address address, std::uint8_t* rx, std::uint16_t size,
                                        i2c::AddressPolicy policy = i2c::AddressPolicy::standard_only) noexcept
        requires dma_supported {
        return platform::st::detail::readDMA(nativeHandle(), seq_, address, rx, size, policy);
    }
    [[nodiscard]] static Status writeRegisterDMA(i2c::Address address, std::uint16_t reg,
                                                 i2c::RegisterAddressSize reg_size,
                                                 const std::uint8_t* tx, std::uint16_t size) noexcept
        requires dma_supported {
        return platform::st::detail::writeRegisterDMA(nativeHandle(), seq_, address, reg, reg_size, tx, size);
    }
    [[nodiscard]] static Status readRegisterDMA(i2c::Address address, std::uint16_t reg,
                                                i2c::RegisterAddressSize reg_size,
                                                std::uint8_t* rx, std::uint16_t size) noexcept
        requires dma_supported {
        return platform::st::detail::readRegisterDMA(nativeHandle(), seq_, address, reg, reg_size, rx, size);
    }
    [[nodiscard]] static Status writeReadDMA(i2c::Address address, const std::uint8_t* tx, std::uint16_t tx_size,
                                             std::uint8_t* rx, std::uint16_t rx_size) noexcept
        requires dma_supported {
        return platform::st::detail::writeReadDMA(nativeHandle(), seq_, address, tx, tx_size, rx, rx_size);
    }

#if USE_HAL_I2C_REGISTER_CALLBACKS == 1
    [[nodiscard]] static Status bindCompleteHandler(Handler handler) noexcept {
        if (handler == nullptr) return Status::error;
        const auto s = platform::st::detail::bindCompleteHandlers(
            nativeHandle(),
            [](I2C_HandleTypeDef* h) {
                platform::st::detail::handleMasterTxComplete(*h, seq_, completeHandler_, errorHandler_);
            },
            [](I2C_HandleTypeDef*) {
                seq_.clear();
                if (completeHandler_) completeHandler_();
            });
        if (s == Status::ok) completeHandler_ = handler;
        return s;
    }
    [[nodiscard]] static Status bindErrorHandler(ErrorHandler handler) noexcept {
        if (handler == nullptr) return Status::error;
        const auto s = platform::st::detail::bindErrorHandler(
            nativeHandle(),
            [](I2C_HandleTypeDef* h) {
                seq_.clear();
                if (errorHandler_) {
                    const auto errs = platform::st::detail::getError(*h);
                    errorHandler_(errs != i2c::ErrorFlags::none ? errs : i2c::ErrorFlags::other);
                }
            });
        if (s == Status::ok) errorHandler_ = handler;
        return s;
    }
#endif

private:
    inline static platform::st::detail::I2cSeqState seq_{};
#if USE_HAL_I2C_REGISTER_CALLBACKS == 1
    inline static Handler completeHandler_{};
    inline static ErrorHandler errorHandler_{};
#endif

    static I2C_HandleTypeDef& nativeHandle() noexcept {
        return platform::st::detail::i2cHandle<PhysicalId>();
    }
};

} // namespace bsp

#endif // BSP_ST_I2C_ENABLED
