#pragma once

#include <concepts>
#include "BSP/platform/ST/common/hal_peripheral.hpp"
#include "BSP/interface/peripheral/backend.hpp"
#include "BSP/interface/peripheral/fdcan/types.hpp"
#include "BSP/interface/types.hpp"
#include "BSP/platform/platform.hpp"

#if BSP_ST_FDCAN_ENABLED

#include "BSP/platform/ST/common/fdcan/detail/fdcan_platform.hpp"
#include "BSP/platform/ST/common/fdcan/detail/fdcan_instances.hpp"

namespace bsp::platform::st {
// 过滤策略扩展点：配置标准/扩展过滤器及全局过滤策略，默认全部接收。
// 在应用 .cpp 的 bsp::platform::st 命名空间提供同签名的普通定义即可覆盖弱定义的默认实现。
[[nodiscard]] Status configureFilters(FDCAN_HandleTypeDef& handle) noexcept;

// 通知策略扩展点：默认启用已分配 RX FIFO、发送缓冲区完成（TX_COMPLETE）、普通错误及总线状态通知。
[[nodiscard]] Status configureNotifications(FDCAN_HandleTypeDef& handle) noexcept;
} // namespace bsp::platform::st

namespace bsp::platform::st::detail {
Status readConfig(const FDCAN_HandleTypeDef& handle, fdcan::Config& config) noexcept;
Status writeConfig(FDCAN_HandleTypeDef& handle, bool& prepared, const fdcan::Config& config) noexcept;
Status setFilter(FDCAN_HandleTypeDef& handle, bool& prepared, const fdcan::Filter& filter) noexcept;
Status start(FDCAN_HandleTypeDef& handle, bool& prepared) noexcept;
Status stop(FDCAN_HandleTypeDef& handle) noexcept;
fdcan::ErrorFlags getError(const FDCAN_HandleTypeDef& handle) noexcept;
fdcan::ErrorFlags consumeError(FDCAN_HandleTypeDef& handle) noexcept;
fdcan::ErrorFlags getErrorStatus(const FDCAN_HandleTypeDef& handle, std::uint32_t events) noexcept;
Status transmit(FDCAN_HandleTypeDef& handle, const fdcan::FrameHeader& header,
                const std::uint8_t* data) noexcept;
Status receive(FDCAN_HandleTypeDef& handle, fdcan::RxLocation location,
               fdcan::FrameHeader& header, std::uint8_t* data) noexcept;
std::uint32_t txFree(FDCAN_HandleTypeDef& handle) noexcept;
std::uint32_t rxPending(FDCAN_HandleTypeDef& handle, fdcan::RxLocation location) noexcept;
std::uint32_t rxFree(FDCAN_HandleTypeDef& handle, fdcan::RxLocation location) noexcept;

using NativeFdcanHandler = void (*)(FDCAN_HandleTypeDef*);
using NativeFdcanEventHandler = void (*)(FDCAN_HandleTypeDef*, std::uint32_t);
Status bindErrorHandler(FDCAN_HandleTypeDef& handle, NativeFdcanHandler error,
                        NativeFdcanEventHandler status) noexcept;
Status bindRxFifo0Handler(FDCAN_HandleTypeDef& handle, NativeFdcanEventHandler handler) noexcept;
Status bindRxFifo1Handler(FDCAN_HandleTypeDef& handle, NativeFdcanEventHandler handler) noexcept;
Status bindTxCompleteHandler(FDCAN_HandleTypeDef& handle, NativeFdcanEventHandler handler) noexcept;
} // namespace bsp::platform::st::detail

namespace bsp {

template <class SeriesT, std::size_t PhysicalId>
struct Backend<platform::Stm32Hal, SeriesT, Peripheral::Fdcan, PhysicalId> {
    static_assert(std::same_as<SeriesT, platform::st::detail::ActiveSeries>,
                  "Backend series must match the selected STM32 HAL");
    static_assert(platform::st::detail::isFdcanInstance(PhysicalId),
                  "FDCAN instance is not available in this build");
    static_assert(USE_HAL_FDCAN_REGISTER_CALLBACKS == 1,
                  "FDCAN backend requires USE_HAL_FDCAN_REGISTER_CALLBACKS=1 in the Cube HAL configuration");

    static constexpr Peripheral peripheral = Peripheral::Fdcan;
    static constexpr PhysicalResourceKey physical_resource{PhysicalController::Fdcan, PhysicalId};
    using Status = bsp::Status;
    using Configuration = fdcan::Config;
    using Filter = fdcan::Filter;
    using TxHeader = fdcan::FrameHeader;
    using RxHeader = fdcan::FrameHeader;
    using Handler = fdcan::Handler;
    using ErrorHandler = fdcan::ErrorHandler;
    static constexpr std::size_t max_payload_size = 64;

    Backend() = delete;

    [[nodiscard]] static Status readConfig(Configuration& config) noexcept {
        return platform::st::detail::readConfig(nativeHandle(), config);
    }
    [[nodiscard]] static Status writeConfig(const Configuration& config) noexcept {
        return platform::st::detail::writeConfig(nativeHandle(), prepared_, config);
    }
    [[nodiscard]] static Status setFilter(const Filter& filter) noexcept {
        return platform::st::detail::setFilter(nativeHandle(), prepared_, filter);
    }

    // HAL 初始化后、通知关闭时绑定非空处理函数。
    // 两个原生回调全部注册成功才替换处理函数；失败时调用方不得继续启动。
    [[nodiscard]] static Status bindErrorHandler(ErrorHandler handler) noexcept {
        if (handler == nullptr) return Status::error;
        const auto status = platform::st::detail::bindErrorHandler(
            nativeHandle(),
            [](FDCAN_HandleTypeDef* handle) {
                const auto flags = platform::st::detail::consumeError(*handle);
                if (errorHandler_ != nullptr && flags != fdcan::ErrorFlags::none) {
                    errorHandler_(flags);
                }
            },
            [](FDCAN_HandleTypeDef* handle, std::uint32_t events) {
                const auto flags = platform::st::detail::getErrorStatus(*handle, events);
                if (errorHandler_ != nullptr && flags != fdcan::ErrorFlags::none) {
                    errorHandler_(flags);
                }
            });
        if (status == Status::ok) errorHandler_ = handler;
        return status;
    }

    [[nodiscard]] static Status bindRxFifo0Handler(Handler handler) noexcept {
        if (handler == nullptr) return Status::error;
        const auto status = platform::st::detail::bindRxFifo0Handler(
            nativeHandle(),
            [](FDCAN_HandleTypeDef*, std::uint32_t) { if (rxFifo0Handler_) rxFifo0Handler_(); });
        if (status == Status::ok) rxFifo0Handler_ = handler;
        return status;
    }

    [[nodiscard]] static Status bindRxFifo1Handler(Handler handler) noexcept {
        if (handler == nullptr) return Status::error;
        const auto status = platform::st::detail::bindRxFifo1Handler(
            nativeHandle(),
            [](FDCAN_HandleTypeDef*, std::uint32_t) { if (rxFifo1Handler_) rxFifo1Handler_(); });
        if (status == Status::ok) rxFifo1Handler_ = handler;
        return status;
    }

    [[nodiscard]] static Status bindTxCompleteHandler(Handler handler) noexcept {
        if (handler == nullptr) return Status::error;
        const auto status = platform::st::detail::bindTxCompleteHandler(
            nativeHandle(),
            [](FDCAN_HandleTypeDef*, std::uint32_t) { if (txCompleteHandler_) txCompleteHandler_(); });
        if (status == Status::ok) txCompleteHandler_ = handler;
        return status;
    }

    [[nodiscard]] static fdcan::ErrorFlags getError() noexcept {
        return platform::st::detail::getError(nativeHandle());
    }

    [[nodiscard]] static Status start() noexcept {
        return platform::st::detail::start(nativeHandle(), prepared_);
    }
    [[nodiscard]] static Status stop() noexcept {
        return platform::st::detail::stop(nativeHandle());
    }

    // 内部补齐对齐的 64 字节载荷缓冲；零长度及远程帧允许空指针。
    [[nodiscard]] static Status transmit(const TxHeader& header, const std::uint8_t* data) noexcept {
        return platform::st::detail::transmit(nativeHandle(), header, data);
    }

    [[nodiscard]] static Status receive(fdcan::RxLocation location, RxHeader& header, std::uint8_t* data) noexcept {
        return platform::st::detail::receive(nativeHandle(), location, header, data);
    }

    [[nodiscard]] static std::uint32_t txFree() noexcept {
        return platform::st::detail::txFree(nativeHandle());
    }
    [[nodiscard]] static std::uint32_t rxPending(fdcan::RxLocation location) noexcept {
        return platform::st::detail::rxPending(nativeHandle(), location);
    }
    [[nodiscard]] static std::uint32_t rxFree(fdcan::RxLocation location) noexcept {
        return platform::st::detail::rxFree(nativeHandle(), location);
    }

private:
    inline static bool prepared_{false};
    inline static Handler rxFifo0Handler_{};
    inline static Handler rxFifo1Handler_{};
    inline static Handler txCompleteHandler_{};
    inline static ErrorHandler errorHandler_{};

    static FDCAN_HandleTypeDef& nativeHandle() noexcept {
        return platform::st::detail::fdcanHandle<PhysicalId>();
    }
};

} // namespace bsp

#endif // BSP_ST_FDCAN_ENABLED
