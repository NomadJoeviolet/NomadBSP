#pragma once

#include <concepts>
#include <cstddef>
#include <cstdint>
#include "BSP/interface/peripheral/backend.hpp"
#include "BSP/interface/peripheral/spi/types.hpp"
#include "BSP/interface/types.hpp"
#include "BSP/platform/ST/common/hal_peripheral.hpp"
#include "BSP/platform/platform.hpp"

#if BSP_ST_SPI_ENABLED

#include <spi_platform.hpp>
#include "BSP/platform/ST/common/spi/detail/spi_instances.hpp"

namespace bsp::platform::st::detail {

Status readConfig(const SPI_HandleTypeDef& handle, spi::Config& config) noexcept;
bool spiBusy(SPI_HandleTypeDef& handle) noexcept;
spi::ErrorFlags getError(SPI_HandleTypeDef& handle) noexcept;

Status transmitBlocking(SPI_HandleTypeDef& handle, spi::FrameSize frame_size,
                        const void* tx, std::uint16_t count, std::uint32_t timeout) noexcept;
Status receiveBlocking(SPI_HandleTypeDef& handle, spi::FrameSize frame_size,
                       void* rx, std::uint16_t count, std::uint32_t timeout) noexcept;
Status exchangeBlocking(SPI_HandleTypeDef& handle, spi::FrameSize frame_size,
                        const void* tx, void* rx, std::uint16_t count, std::uint32_t timeout) noexcept;
Status transmitIT(SPI_HandleTypeDef& handle, spi::FrameSize frame_size,
                  const void* tx, std::uint16_t count) noexcept;
Status receiveIT(SPI_HandleTypeDef& handle, spi::FrameSize frame_size,
                 void* rx, std::uint16_t count) noexcept;
Status exchangeIT(SPI_HandleTypeDef& handle, spi::FrameSize frame_size,
                  const void* tx, void* rx, std::uint16_t count) noexcept;
Status transmitDMA(SPI_HandleTypeDef& handle, spi::FrameSize frame_size,
                   const void* tx, std::uint16_t count) noexcept;
Status receiveDMA(SPI_HandleTypeDef& handle, spi::FrameSize frame_size,
                  void* rx, std::uint16_t count) noexcept;
Status exchangeDMA(SPI_HandleTypeDef& handle, spi::FrameSize frame_size,
                   const void* tx, void* rx, std::uint16_t count) noexcept;

Status abort(SPI_HandleTypeDef& handle) noexcept;

using NativeSpiHandler = void (*)(SPI_HandleTypeDef*);
Status bindCompleteHandler(SPI_HandleTypeDef& handle, NativeSpiHandler handler) noexcept;
Status bindErrorHandler(SPI_HandleTypeDef& handle, NativeSpiHandler handler) noexcept;

} // namespace bsp::platform::st::detail

namespace bsp {

template<class SeriesT, std::size_t PhysicalId>
struct Backend<platform::Stm32Hal, SeriesT, Peripheral::Spi, PhysicalId> {
    static_assert(std::same_as<SeriesT, platform::st::detail::ActiveSeries>,
                  "Backend series must match the selected STM32 HAL");
    static_assert(platform::st::detail::isSpiInstance(PhysicalId),
                  "SPI instance is not available in this build");

    static constexpr Peripheral peripheral = Peripheral::Spi;
    static constexpr PhysicalResourceKey physical_resource{PhysicalController::Spi, PhysicalId};
    static constexpr bool interrupt_supported = (USE_HAL_SPI_REGISTER_CALLBACKS == 1);
    static constexpr bool dma_supported = interrupt_supported && (BSP_ST_SPI_DMA_ENABLED == 1);

    using Status = bsp::Status;
    using Configuration = spi::Config;
    using Handler = spi::Handler;
    using ErrorHandler = spi::ErrorHandler;
    static constexpr std::size_t max_transfer_size = 65535;

    Backend() = delete;

    [[nodiscard]] static Status readConfig(Configuration& config) noexcept {
        return platform::st::detail::readConfig(nativeHandle(), config);
    }
    [[nodiscard]] static bool busy() noexcept { return platform::st::detail::spiBusy(nativeHandle()); }
    [[nodiscard]] static spi::ErrorFlags getError() noexcept { return platform::st::detail::getError(nativeHandle()); }
    [[nodiscard]] static Status abort() noexcept { return platform::st::detail::abort(nativeHandle()); }

    template<spi::Frame F>
    [[nodiscard]] static Status transmitBlocking(const F* tx, std::uint16_t count, std::uint32_t timeout) noexcept {
        return platform::st::detail::transmitBlocking(nativeHandle(), frameSizeOf<F>(), tx, count, timeout);
    }
    template<spi::Frame F>
    [[nodiscard]] static Status receiveBlocking(F* rx, std::uint16_t count, std::uint32_t timeout) noexcept {
        return platform::st::detail::receiveBlocking(nativeHandle(), frameSizeOf<F>(), rx, count, timeout);
    }
    template<spi::Frame F>
    [[nodiscard]] static Status exchangeBlocking(const F* tx, F* rx, std::uint16_t count, std::uint32_t timeout) noexcept {
        return platform::st::detail::exchangeBlocking(nativeHandle(), frameSizeOf<F>(), tx, rx, count, timeout);
    }

    template<spi::Frame F>
    [[nodiscard]] static Status transmitIT(const F* tx, std::uint16_t count) noexcept {
        requireInterrupt();
        return platform::st::detail::transmitIT(nativeHandle(), frameSizeOf<F>(), tx, count);
    }
    template<spi::Frame F>
    [[nodiscard]] static Status receiveIT(F* rx, std::uint16_t count) noexcept {
        requireInterrupt();
        return platform::st::detail::receiveIT(nativeHandle(), frameSizeOf<F>(), rx, count);
    }
    template<spi::Frame F>
    [[nodiscard]] static Status exchangeIT(const F* tx, F* rx, std::uint16_t count) noexcept {
        requireInterrupt();
        return platform::st::detail::exchangeIT(nativeHandle(), frameSizeOf<F>(), tx, rx, count);
    }

    template<spi::Frame F>
    [[nodiscard]] static Status transmitDMA(const F* tx, std::uint16_t count) noexcept {
        requireDma();
        return platform::st::detail::transmitDMA(nativeHandle(), frameSizeOf<F>(), tx, count);
    }
    template<spi::Frame F>
    [[nodiscard]] static Status receiveDMA(F* rx, std::uint16_t count) noexcept {
        requireDma();
        return platform::st::detail::receiveDMA(nativeHandle(), frameSizeOf<F>(), rx, count);
    }
    template<spi::Frame F>
    [[nodiscard]] static Status exchangeDMA(const F* tx, F* rx, std::uint16_t count) noexcept {
        requireDma();
        return platform::st::detail::exchangeDMA(nativeHandle(), frameSizeOf<F>(), tx, rx, count);
    }

#if USE_HAL_SPI_REGISTER_CALLBACKS == 1
    [[nodiscard]] static Status bindCompleteHandler(Handler handler) noexcept {
        if (handler == nullptr) return Status::error;
        const auto s = platform::st::detail::bindCompleteHandler(
            nativeHandle(), [](SPI_HandleTypeDef*) { if (completeHandler_) completeHandler_(); });
        if (s == Status::ok) completeHandler_ = handler;
        return s;
    }
    [[nodiscard]] static Status bindErrorHandler(ErrorHandler handler) noexcept {
        if (handler == nullptr) return Status::error;
        const auto s = platform::st::detail::bindErrorHandler(
            nativeHandle(), [](SPI_HandleTypeDef* h) {
                if (errorHandler_) {
                    const auto errs = platform::st::detail::getError(*h);
                    errorHandler_(errs != spi::ErrorFlags::none ? errs : spi::ErrorFlags::other);
                }
            });
        if (s == Status::ok) errorHandler_ = handler;
        return s;
    }
#endif

private:
    template<spi::Frame F>
    static consteval spi::FrameSize frameSizeOf() noexcept {
        return sizeof(F) == 1u ? spi::FrameSize::eight_bit : spi::FrameSize::sixteen_bit;
    }
    static consteval void requireInterrupt() noexcept {
        static_assert(interrupt_supported || sizeof(SeriesT) == 0,
                      "SPI interrupt transfers require USE_HAL_SPI_REGISTER_CALLBACKS=1");
    }
    static consteval void requireDma() noexcept {
        static_assert(dma_supported || sizeof(SeriesT) == 0,
                      "SPI DMA transfers require HAL DMA and USE_HAL_SPI_REGISTER_CALLBACKS=1");
    }

#if USE_HAL_SPI_REGISTER_CALLBACKS == 1
    inline static Handler completeHandler_{};
    inline static ErrorHandler errorHandler_{};
#endif

    static SPI_HandleTypeDef& nativeHandle() noexcept {
        return platform::st::detail::spiHandle<PhysicalId>();
    }
};

} // namespace bsp

#endif // BSP_ST_SPI_ENABLED
