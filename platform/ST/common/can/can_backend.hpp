#pragma once

#include <concepts>
#include "BSP/platform/ST/common/hal_peripheral.hpp"
#include "BSP/interface/peripheral/backend.hpp"
#include "BSP/interface/peripheral/can/types.hpp"
#include "BSP/interface/types.hpp"
#include "BSP/platform/platform.hpp"

#if BSP_ST_CAN_ENABLED

#include "BSP/platform/ST/common/can/detail/can_platform.hpp"
#include "BSP/platform/ST/common/can/detail/can_instances.hpp"

namespace bsp::platform::st {
// 过滤策略与通知策略扩展点：在应用 .cpp 的 bsp::platform::st 命名空间提供同签名的
// 普通定义即可覆盖弱定义的默认实现。
[[nodiscard]] Status configureFilters(CAN_HandleTypeDef& handle) noexcept;
[[nodiscard]] Status configureNotifications(CAN_HandleTypeDef& handle) noexcept;
} // namespace bsp::platform::st

namespace bsp::platform::st::detail {

Status readConfig(const CAN_HandleTypeDef& handle, can::Config& config) noexcept;
Status writeConfig(CAN_HandleTypeDef& handle, bool& prepared, const can::Config& config) noexcept;
Status setFilter(CAN_HandleTypeDef& handle, bool& prepared, const can::Filter& filter) noexcept;
Status start(CAN_HandleTypeDef& handle, bool& prepared) noexcept;
Status stop(CAN_HandleTypeDef& handle) noexcept;
Status transmit(CAN_HandleTypeDef& handle, const can::FrameHeader& header, const std::uint8_t* data) noexcept;
Status receive(CAN_HandleTypeDef& handle, can::RxLocation location,
               can::FrameHeader& header, std::uint8_t* data) noexcept;
std::uint32_t txFree(CAN_HandleTypeDef& handle) noexcept;
std::uint32_t rxPending(CAN_HandleTypeDef& handle, can::RxLocation location) noexcept;
std::uint32_t rxFree(CAN_HandleTypeDef& handle, can::RxLocation location) noexcept;
can::ErrorFlags getError(const CAN_HandleTypeDef& handle) noexcept;

// 定义仅在 HAL 开启回调注册时提供；Backend 在实例化时检查该配置。
using NativeHandler = void (*)(CAN_HandleTypeDef*);
Status bindRxFifo0Handler(CAN_HandleTypeDef& handle, NativeHandler handler) noexcept;
Status bindRxFifo1Handler(CAN_HandleTypeDef& handle, NativeHandler handler) noexcept;
Status bindTxCompleteHandler(CAN_HandleTypeDef& handle, NativeHandler handler) noexcept;
Status bindErrorHandler(CAN_HandleTypeDef& handle, NativeHandler handler) noexcept;

} // namespace bsp::platform::st::detail

namespace bsp {

template<class SeriesT, std::size_t PhysicalId>
struct Backend<platform::Stm32Hal, SeriesT, Peripheral::Can, PhysicalId> {
    static_assert(std::same_as<SeriesT, platform::st::detail::ActiveSeries>,
                  "Backend series must match the selected STM32 HAL");
    static_assert(platform::st::detail::isCanInstance(PhysicalId),
                  "CAN instance is not available in this build");
    static_assert(USE_HAL_CAN_REGISTER_CALLBACKS == 1,
                  "CAN backend requires USE_HAL_CAN_REGISTER_CALLBACKS=1 in the Cube HAL configuration");

    static constexpr Peripheral peripheral = Peripheral::Can;
    static constexpr PhysicalResourceKey physical_resource{PhysicalController::Can, PhysicalId};
    using Status = bsp::Status;
    using Configuration = can::Config;
    using Filter = can::Filter;
    using TxHeader = can::FrameHeader;
    using RxHeader = can::FrameHeader;
    using Handler = can::Handler;
    using ErrorHandler = can::ErrorHandler;
    static constexpr std::size_t max_payload_size = 8;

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

    // HAL 初始化后、通知开启前绑定；任一绑定失败时，调用方不得继续启动。
    [[nodiscard]] static Status bindRxFifo0Handler(Handler handler) noexcept {
        if (handler == nullptr) return Status::error;
        const auto status = platform::st::detail::bindRxFifo0Handler(
            nativeHandle(), [](CAN_HandleTypeDef*) { if (rxFifo0Handler_) rxFifo0Handler_(); });
        if (status == Status::ok) rxFifo0Handler_ = handler;
        return status;
    }

    [[nodiscard]] static Status bindRxFifo1Handler(Handler handler) noexcept {
        if (handler == nullptr) return Status::error;
        const auto status = platform::st::detail::bindRxFifo1Handler(
            nativeHandle(), [](CAN_HandleTypeDef*) { if (rxFifo1Handler_) rxFifo1Handler_(); });
        if (status == Status::ok) rxFifo1Handler_ = handler;
        return status;
    }

    [[nodiscard]] static Status bindTxCompleteHandler(Handler handler) noexcept {
        if (handler == nullptr) return Status::error;
        const auto status = platform::st::detail::bindTxCompleteHandler(
            nativeHandle(), [](CAN_HandleTypeDef*) { if (txCompleteHandler_) txCompleteHandler_(); });
        // 三个邮箱均注册成功后才发布。部分注册失败时保留旧入口；首次失败不调用空指针。
        if (status == Status::ok) txCompleteHandler_ = handler;
        return status;
    }

    [[nodiscard]] static Status bindErrorHandler(ErrorHandler handler) noexcept {
        if (handler == nullptr) return Status::error;
        const auto status = platform::st::detail::bindErrorHandler(
            nativeHandle(), [](CAN_HandleTypeDef* handle) {
                const auto flags = platform::st::detail::getError(*handle);
                if (errorHandler_ != nullptr && flags != can::ErrorFlags::none) errorHandler_(flags);
            });
        if (status == Status::ok) errorHandler_ = handler;
        return status;
    }

    [[nodiscard]] static can::ErrorFlags getError() noexcept {
        return platform::st::detail::getError(nativeHandle());
    }

    // 首次准备过滤器和通知；stop/start 不重复准备。期间不能另行重置或重新初始化硬件。
    [[nodiscard]] static Status start() noexcept {
        return platform::st::detail::start(nativeHandle(), prepared_);
    }
    [[nodiscard]] static Status stop() noexcept {
        return platform::st::detail::stop(nativeHandle());
    }

    // 内部自动补齐 HAL 所需的 8 字节载荷缓冲；零长度及远程帧允许空指针。
    [[nodiscard]] static Status transmit(const TxHeader& header, const std::uint8_t* data) noexcept {
        return platform::st::detail::transmit(nativeHandle(), header, data);
    }

    // data 提供至少 8 字节可写空间；HAL 读取后自行释放接收槽位。
    [[nodiscard]] static Status receive(can::RxLocation location, RxHeader& header, std::uint8_t* data) noexcept {
        return platform::st::detail::receive(nativeHandle(), location, header, data);
    }

    // 单位均为帧/槽位。txFree 是三个邮箱中的空闲数量，不代表资源预留。
    [[nodiscard]] static std::uint32_t txFree() noexcept {
        return platform::st::detail::txFree(nativeHandle());
    }
    [[nodiscard]] static std::uint32_t rxPending(can::RxLocation location) noexcept {
        return platform::st::detail::rxPending(nativeHandle(), location);
    }
    [[nodiscard]] static std::uint32_t rxFree(can::RxLocation location) noexcept {
        return platform::st::detail::rxFree(nativeHandle(), location);
    }

private:
    inline static bool prepared_{false};
    inline static Handler rxFifo0Handler_{};
    inline static Handler rxFifo1Handler_{};
    inline static Handler txCompleteHandler_{};
    inline static ErrorHandler errorHandler_{};

    static CAN_HandleTypeDef& nativeHandle() noexcept {
        return platform::st::detail::canHandle<PhysicalId>();
    }
};

} // namespace bsp

#endif // BSP_ST_CAN_ENABLED
