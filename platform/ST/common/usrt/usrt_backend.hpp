#pragma once

#include <concepts>
#include <cstddef>
#include <cstdint>
#include "BSP/interface/peripheral/backend.hpp"
#include "BSP/interface/types.hpp"
#include "BSP/interface/peripheral/usrt/types.hpp"
#include "BSP/platform/ST/common/hal_peripheral.hpp"
#include "BSP/platform/platform.hpp"

#if BSP_ST_USRT_ENABLED

#include <usrt_platform.hpp>
#include "BSP/platform/ST/common/usrt/detail/usrt_instances.hpp"

namespace bsp::platform::st::detail {

Status readConfig(const USART_HandleTypeDef& handle, usrt::Config& config) noexcept;
bool usrtBusy(USART_HandleTypeDef& handle) noexcept;
usrt::ErrorFlags getError(USART_HandleTypeDef& handle) noexcept;

Status transmitBlocking(USART_HandleTypeDef& handle, const std::uint8_t* tx, std::uint16_t size, std::uint32_t timeout) noexcept;
Status receiveBlocking(USART_HandleTypeDef& handle, std::uint8_t* rx, std::uint16_t size, std::uint32_t timeout) noexcept;
Status exchangeBlocking(USART_HandleTypeDef& handle, const std::uint8_t* tx, std::uint8_t* rx,
                        std::uint16_t size, std::uint32_t timeout) noexcept;
Status transmitIT(USART_HandleTypeDef& handle, const std::uint8_t* tx, std::uint16_t size) noexcept;
Status receiveIT(USART_HandleTypeDef& handle, std::uint8_t* rx, std::uint16_t size) noexcept;
Status exchangeIT(USART_HandleTypeDef& handle, const std::uint8_t* tx, std::uint8_t* rx, std::uint16_t size) noexcept;
Status transmitDMA(USART_HandleTypeDef& handle, const std::uint8_t* tx, std::uint16_t size) noexcept;
Status receiveDMA(USART_HandleTypeDef& handle, std::uint8_t* rx, std::uint16_t size) noexcept;
Status exchangeDMA(USART_HandleTypeDef& handle, const std::uint8_t* tx, std::uint8_t* rx, std::uint16_t size) noexcept;
Status abort(USART_HandleTypeDef& handle) noexcept;

using NativeUsrtHandler = void (*)(USART_HandleTypeDef*);
Status bindCompleteHandler(USART_HandleTypeDef& handle, NativeUsrtHandler handler) noexcept;
Status bindErrorHandler(USART_HandleTypeDef& handle, NativeUsrtHandler handler) noexcept;

} // namespace bsp::platform::st::detail

namespace bsp {

template<class SeriesT, std::size_t PhysicalId>
struct Backend<platform::Stm32Hal, SeriesT, Peripheral::Usrt, PhysicalId> {
    static_assert(std::same_as<SeriesT, platform::st::detail::ActiveSeries>,
                  "Backend series must match the selected STM32 HAL");
    static_assert(platform::st::detail::isUsrtInstance(PhysicalId),
                  "USRT synchronous instance is not available in this build");

    static constexpr Peripheral peripheral = Peripheral::Usrt;
    static constexpr PhysicalResourceKey physical_resource{PhysicalController::Usart, PhysicalId};
    static constexpr bool interrupt_supported = (USE_HAL_USART_REGISTER_CALLBACKS == 1);
    static constexpr bool dma_supported = interrupt_supported && (BSP_ST_USRT_DMA_ENABLED == 1);

    using Status = bsp::Status;
    using Configuration = usrt::Config;
    using Handler = usrt::Handler;
    using ErrorHandler = usrt::ErrorHandler;
    static constexpr std::size_t max_transfer_size = 65535;

    Backend() = delete;

    [[nodiscard]] static Status readConfig(Configuration& config) noexcept {
        return platform::st::detail::readConfig(nativeHandle(), config);
    }
    [[nodiscard]] static bool busy() noexcept { return platform::st::detail::usrtBusy(nativeHandle()); }
    [[nodiscard]] static usrt::ErrorFlags getError() noexcept { return platform::st::detail::getError(nativeHandle()); }
    [[nodiscard]] static Status abort() noexcept { return platform::st::detail::abort(nativeHandle()); }

    [[nodiscard]] static Status transmitBlocking(const std::uint8_t* tx, std::uint16_t size, std::uint32_t timeout) noexcept {
        return platform::st::detail::transmitBlocking(nativeHandle(), tx, size, timeout);
    }
    [[nodiscard]] static Status receiveBlocking(std::uint8_t* rx, std::uint16_t size, std::uint32_t timeout) noexcept {
        return platform::st::detail::receiveBlocking(nativeHandle(), rx, size, timeout);
    }
    [[nodiscard]] static Status exchangeBlocking(const std::uint8_t* tx, std::uint8_t* rx,
                                                 std::uint16_t size, std::uint32_t timeout) noexcept {
        return platform::st::detail::exchangeBlocking(nativeHandle(), tx, rx, size, timeout);
    }

    [[nodiscard]] static Status transmitIT(const std::uint8_t* tx, std::uint16_t size) noexcept {
        requireInterrupt();
        return platform::st::detail::transmitIT(nativeHandle(), tx, size);
    }
    [[nodiscard]] static Status receiveIT(std::uint8_t* rx, std::uint16_t size) noexcept {
        requireInterrupt();
        return platform::st::detail::receiveIT(nativeHandle(), rx, size);
    }
    [[nodiscard]] static Status exchangeIT(const std::uint8_t* tx, std::uint8_t* rx, std::uint16_t size) noexcept {
        requireInterrupt();
        return platform::st::detail::exchangeIT(nativeHandle(), tx, rx, size);
    }

    [[nodiscard]] static Status transmitDMA(const std::uint8_t* tx, std::uint16_t size) noexcept {
        requireDma();
        return platform::st::detail::transmitDMA(nativeHandle(), tx, size);
    }
    [[nodiscard]] static Status receiveDMA(std::uint8_t* rx, std::uint16_t size) noexcept {
        requireDma();
        return platform::st::detail::receiveDMA(nativeHandle(), rx, size);
    }
    [[nodiscard]] static Status exchangeDMA(const std::uint8_t* tx, std::uint8_t* rx, std::uint16_t size) noexcept {
        requireDma();
        return platform::st::detail::exchangeDMA(nativeHandle(), tx, rx, size);
    }

#if USE_HAL_USART_REGISTER_CALLBACKS == 1
    [[nodiscard]] static Status bindCompleteHandler(Handler handler) noexcept {
        if (handler == nullptr) return Status::error;
        const auto s = platform::st::detail::bindCompleteHandler(
            nativeHandle(), [](USART_HandleTypeDef*) { if (completeHandler_) completeHandler_(); });
        if (s == Status::ok) completeHandler_ = handler;
        return s;
    }
    [[nodiscard]] static Status bindErrorHandler(ErrorHandler handler) noexcept {
        if (handler == nullptr) return Status::error;
        const auto s = platform::st::detail::bindErrorHandler(
            nativeHandle(), [](USART_HandleTypeDef* h) {
                if (errorHandler_) {
                    const auto errs = platform::st::detail::getError(*h);
                    errorHandler_(errs != usrt::ErrorFlags::none ? errs : usrt::ErrorFlags::other);
                }
            });
        if (s == Status::ok) errorHandler_ = handler;
        return s;
    }
#endif

private:
    static consteval void requireInterrupt() noexcept {
        static_assert(interrupt_supported || sizeof(SeriesT) == 0,
                      "USRT interrupt transfers require USE_HAL_USART_REGISTER_CALLBACKS=1");
    }
    static consteval void requireDma() noexcept {
        static_assert(dma_supported || sizeof(SeriesT) == 0,
                      "USRT DMA transfers require HAL DMA and USE_HAL_USART_REGISTER_CALLBACKS=1");
    }

#if USE_HAL_USART_REGISTER_CALLBACKS == 1
    inline static Handler completeHandler_{};
    inline static ErrorHandler errorHandler_{};
#endif

    static USART_HandleTypeDef& nativeHandle() noexcept {
        return platform::st::detail::usrtHandle<PhysicalId>();
    }
};

} // namespace bsp

#endif // BSP_ST_USRT_ENABLED
