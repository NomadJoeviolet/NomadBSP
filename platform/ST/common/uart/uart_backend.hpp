#pragma once

#include <concepts>
#include "BSP/interface/peripheral/backend.hpp"
#include "BSP/interface/types.hpp"
#include "BSP/interface/peripheral/uart/types.hpp"
#include "BSP/platform/ST/common/hal_peripheral.hpp"
#include "BSP/platform/platform.hpp"

#if BSP_ST_UART_ENABLED

#include "BSP/platform/ST/common/hal_dma.hpp"
#include "BSP/platform/ST/common/uart/detail/uart_instances.hpp"

namespace bsp::platform::st::detail {

Status readConfig(const UART_HandleTypeDef& handle, uart::Config& config) noexcept;
Status writeConfig(UART_HandleTypeDef& handle, const uart::Config& config) noexcept;
Status transmitBlocking(UART_HandleTypeDef& handle, const std::uint8_t* data, std::uint16_t size, std::uint32_t timeout) noexcept;
Status receiveBlocking(UART_HandleTypeDef& handle, std::uint8_t* data, std::uint16_t size, std::uint32_t timeout) noexcept;
Status receiveToIdleBlocking(UART_HandleTypeDef& handle, std::uint8_t* data, std::uint16_t size,
                             std::uint16_t& received, std::uint32_t timeout) noexcept;
Status transmitIT(UART_HandleTypeDef& handle, const std::uint8_t* data, std::uint16_t size) noexcept;
Status receiveIT(UART_HandleTypeDef& handle, std::uint8_t* data, std::uint16_t size) noexcept;
Status receiveToIdleIT(UART_HandleTypeDef& handle, std::uint8_t* data, std::uint16_t size) noexcept;
Status transmitDMA(UART_HandleTypeDef& handle, const std::uint8_t* data, std::uint16_t size) noexcept;
Status receiveDMA(UART_HandleTypeDef& handle, std::uint8_t* data, std::uint16_t size) noexcept;
Status receiveToIdleDMA(UART_HandleTypeDef& handle, const std::uint8_t* data, std::uint16_t size) noexcept;
bool txBusy(UART_HandleTypeDef& handle) noexcept;
bool rxBusy(UART_HandleTypeDef& handle) noexcept;
uart::ErrorFlags getError(UART_HandleTypeDef& handle) noexcept;
Status abortTransmit(UART_HandleTypeDef& handle) noexcept;
Status abortReceive(UART_HandleTypeDef& handle) noexcept;
Status abort(UART_HandleTypeDef& handle) noexcept;

using NativeUartHandler = void (*)(UART_HandleTypeDef*);
using NativeUartRxEventHandler = void (*)(UART_HandleTypeDef*, std::uint16_t);
Status bindTxCompleteHandler(UART_HandleTypeDef& handle, NativeUartHandler handler) noexcept;
Status bindErrorHandler(UART_HandleTypeDef& handle, NativeUartHandler handler) noexcept;
Status bindRxCallback(UART_HandleTypeDef& handle, bool half, NativeUartHandler handler) noexcept;
Status bindRxEventCallback(UART_HandleTypeDef& handle, NativeUartRxEventHandler event) noexcept;
uart::RxEvent uartRxEvent(UART_HandleTypeDef& handle, std::uint16_t position) noexcept;

} // namespace bsp::platform::st::detail

namespace bsp {

template <class SeriesT, std::size_t PhysicalId>
struct Backend<platform::Stm32Hal, SeriesT, Peripheral::Uart, PhysicalId> {
    static_assert(std::same_as<SeriesT, platform::st::detail::ActiveSeries>,
                  "Backend series must match the selected STM32 HAL");
    static_assert(platform::st::detail::isUartInstance(PhysicalId),
                  "UART instance is not available in this build");

    static constexpr Peripheral peripheral = Peripheral::Uart;
    static constexpr PhysicalResourceKey physical_resource{PhysicalController::Usart, PhysicalId};
    static constexpr bool interrupt_supported = (USE_HAL_UART_REGISTER_CALLBACKS == 1);
    static constexpr bool dma_supported = interrupt_supported && (BSP_ST_UART_DMA_ENABLED == 1);
    // STM32 HAL ReceiveToIdle_IT 在末字节与 IDLE 同拍到达时会报告 0 长度或吞掉 IDLE，仅允许 DMA 使用 single_frame。
    static constexpr bool rx_it_single_frame_supported = false;

    using Status = bsp::Status;
    using Configuration = uart::Config;
    using Handler = uart::Handler;
    using RxHandler = uart::RxHandler;
    using ErrorHandler = uart::ErrorHandler;
    static constexpr std::size_t max_transfer_size = 65535;

    Backend() = delete;

    [[nodiscard]] static Status readConfig(Configuration& config) noexcept {
        return platform::st::detail::readConfig(nativeHandle(), config);
    }
    [[nodiscard]] static Status writeConfig(const Configuration& config) noexcept {
        return platform::st::detail::writeConfig(nativeHandle(), config);
    }

    [[nodiscard]] static Status transmitBlocking(const std::uint8_t* data, std::uint16_t size, std::uint32_t timeout) noexcept {
        return platform::st::detail::transmitBlocking(nativeHandle(), data, size, timeout);
    }
    [[nodiscard]] static Status receiveBlocking(std::uint8_t* data, std::uint16_t size, std::uint32_t timeout) noexcept {
        return platform::st::detail::receiveBlocking(nativeHandle(), data, size, timeout);
    }
    [[nodiscard]] static Status receiveToIdleBlocking(std::uint8_t* data, std::uint16_t size,
                                                      std::uint16_t& received, std::uint32_t timeout) noexcept {
        return platform::st::detail::receiveToIdleBlocking(nativeHandle(), data, size, received, timeout);
    }

    [[nodiscard]] static Status transmitIT(const std::uint8_t* data, std::uint16_t size) noexcept
        requires interrupt_supported {
        return platform::st::detail::transmitIT(nativeHandle(), data, size);
    }
    [[nodiscard]] static Status receiveIT(std::uint8_t* data, std::uint16_t size) noexcept
        requires interrupt_supported {
        return platform::st::detail::receiveIT(nativeHandle(), data, size);
    }
    [[nodiscard]] static Status receiveToIdleIT(std::uint8_t* data, std::uint16_t size) noexcept
        requires interrupt_supported {
        return platform::st::detail::receiveToIdleIT(nativeHandle(), data, size);
    }
    [[nodiscard]] static Status transmitDMA(const std::uint8_t* data, std::uint16_t size) noexcept
        requires dma_supported {
        return platform::st::detail::transmitDMA(nativeHandle(), data, size);
    }
    [[nodiscard]] static Status receiveDMA(std::uint8_t* data, std::uint16_t size) noexcept
        requires dma_supported {
        return platform::st::detail::receiveDMA(nativeHandle(), data, size);
    }
    [[nodiscard]] static Status receiveToIdleDMA(std::uint8_t* data, std::uint16_t size) noexcept
        requires dma_supported {
        return platform::st::detail::receiveToIdleDMA(nativeHandle(), data, size);
    }

    [[nodiscard]] static bool rxCircular() noexcept {
#if BSP_ST_UART_DMA_ENABLED
        return platform::st::detail::dmaCircularSupported(nativeHandle().hdmarx);
#else
        return false;
#endif
    }

    [[nodiscard]] static bool txBusy() noexcept { return platform::st::detail::txBusy(nativeHandle()); }
    [[nodiscard]] static bool rxBusy() noexcept { return platform::st::detail::rxBusy(nativeHandle()); }
    [[nodiscard]] static uart::ErrorFlags getError() noexcept { return platform::st::detail::getError(nativeHandle()); }
    [[nodiscard]] static Status abortTransmit() noexcept { return platform::st::detail::abortTransmit(nativeHandle()); }
    [[nodiscard]] static Status abortReceive() noexcept { return platform::st::detail::abortReceive(nativeHandle()); }
    [[nodiscard]] static Status abort() noexcept { return platform::st::detail::abort(nativeHandle()); }

#if USE_HAL_UART_REGISTER_CALLBACKS == 1
    // 调用方保证 HAL 已初始化、收发均空闲，且绑定非空处理函数串行进行。
    [[nodiscard]] static Status bindTxCompleteHandler(Handler handler) noexcept {
        if (handler == nullptr) return Status::error;
        const auto s = platform::st::detail::bindTxCompleteHandler(
            nativeHandle(), [](UART_HandleTypeDef*) { if (txCompleteHandler_) txCompleteHandler_(); });
        if (s == Status::ok) txCompleteHandler_ = handler;
        return s;
    }
    [[nodiscard]] static Status bindRxCompleteHandler(RxHandler handler) noexcept {
        if (handler == nullptr) return Status::error;
        auto s = platform::st::detail::bindRxCallback(
            nativeHandle(), false,
            [](UART_HandleTypeDef* h) {
                if (rxCompleteHandler_) rxCompleteHandler_({uart::RxEventType::complete, h->RxXferSize});
            });
        if (s == Status::ok) s = ensureRxEventRegistered();
        if (s == Status::ok) rxCompleteHandler_ = handler;
        return s;
    }
    [[nodiscard]] static Status bindRxHalfCompleteHandler(RxHandler handler) noexcept {
        if (handler == nullptr) return Status::error;
        auto s = platform::st::detail::bindRxCallback(
            nativeHandle(), true,
            [](UART_HandleTypeDef* h) {
                if (rxHalfCompleteHandler_) {
                    rxHalfCompleteHandler_({uart::RxEventType::half, static_cast<std::uint16_t>(h->RxXferSize / 2U)});
                }
            });
        if (s == Status::ok) s = ensureRxEventRegistered();
        if (s == Status::ok) rxHalfCompleteHandler_ = handler;
        return s;
    }
    [[nodiscard]] static Status bindRxIdleHandler(RxHandler handler) noexcept {
        if (handler == nullptr) return Status::error;
        const auto s = ensureRxEventRegistered();
        if (s == Status::ok) rxIdleHandler_ = handler;
        return s;
    }
    [[nodiscard]] static Status bindErrorHandler(ErrorHandler handler) noexcept {
        if (handler == nullptr) return Status::error;
        const auto s = platform::st::detail::bindErrorHandler(nativeHandle(),
            [](UART_HandleTypeDef* h) {
                if (errorHandler_) {
                    const auto errs = platform::st::detail::getError(*h);
                    errorHandler_(errs != uart::ErrorFlags::none ? errs : uart::ErrorFlags::other);
                }
            });
        if (s == Status::ok) errorHandler_ = handler;
        return s;
    }
#endif

private:
#if USE_HAL_UART_REGISTER_CALLBACKS == 1
    inline static Handler txCompleteHandler_{};
    inline static RxHandler rxCompleteHandler_{};
    inline static RxHandler rxHalfCompleteHandler_{};
    inline static RxHandler rxIdleHandler_{};
    inline static ErrorHandler errorHandler_{};
    inline static bool rxEventRegistered_{false};

    [[nodiscard]] static Status ensureRxEventRegistered() noexcept {
        if (rxEventRegistered_) return Status::ok;
        const auto s = platform::st::detail::bindRxEventCallback(nativeHandle(), &onRxEvent);
        if (s == Status::ok) rxEventRegistered_ = true;
        return s;
    }

    static void onRxEvent(UART_HandleTypeDef* handle, std::uint16_t position) {
        const auto event = platform::st::detail::uartRxEvent(*handle, position);
        switch (event.type) {
        case uart::RxEventType::complete: if (rxCompleteHandler_) rxCompleteHandler_(event); break;
        case uart::RxEventType::half:     if (rxHalfCompleteHandler_) rxHalfCompleteHandler_(event); break;
        case uart::RxEventType::idle:     if (rxIdleHandler_) rxIdleHandler_(event); break;
        }
    }
#endif

    static UART_HandleTypeDef& nativeHandle() noexcept {
        return platform::st::detail::uartHandle<PhysicalId>();
    }
};

} // namespace bsp

#endif // BSP_ST_UART_ENABLED
