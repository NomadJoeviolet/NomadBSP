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

// 通知策略扩展点：默认启用已分配 RX FIFO、Tx Event FIFO、普通错误及总线状态通知。
// 覆盖后由应用提供完整通知策略；使用默认 TX 路径须已分配 Tx Event FIFO。
[[nodiscard]] Status configureNotifications(FDCAN_HandleTypeDef& handle) noexcept;
} // namespace bsp::platform::st

namespace bsp::platform::st::detail {
// 配置读写和 HAL 操作集中在平台实现中；模板只负责转发和选择实例。
Status readConfig(const FDCAN_HandleTypeDef& handle, fdcan::Config& config) noexcept;
Status writeConfig(FDCAN_HandleTypeDef& handle, const fdcan::Config& config) noexcept;
Status start(FDCAN_HandleTypeDef& handle, bool& prepared) noexcept;
Status stop(FDCAN_HandleTypeDef& handle) noexcept;
fdcan::ErrorFlags getError(const FDCAN_HandleTypeDef& handle) noexcept;
fdcan::ErrorFlags consumeError(FDCAN_HandleTypeDef& handle) noexcept;
fdcan::ErrorFlags getErrorStatus(const FDCAN_HandleTypeDef& handle, std::uint32_t events) noexcept;
Status transmit(FDCAN_HandleTypeDef& handle, const fdcan::FrameHeader& header,
                const std::uint8_t* data) noexcept;
Status receive(FDCAN_HandleTypeDef& handle, fdcan::RxLocation location,
               fdcan::FrameHeader& header, std::uint8_t* data) noexcept;
Status releaseTxEvents(FDCAN_HandleTypeDef& handle) noexcept;
std::uint32_t txFree(FDCAN_HandleTypeDef& handle) noexcept;
std::uint32_t rxPending(FDCAN_HandleTypeDef& handle, fdcan::RxLocation location) noexcept;
std::uint32_t rxFree(FDCAN_HandleTypeDef& handle, fdcan::RxLocation location) noexcept;

using NativeFdcanHandler = void (*)(FDCAN_HandleTypeDef*);
using NativeFdcanEventHandler = void (*)(FDCAN_HandleTypeDef*, std::uint32_t);
Status bindErrorHandler(FDCAN_HandleTypeDef& handle, NativeFdcanHandler error,
                        NativeFdcanEventHandler status) noexcept;
Status bindRxFifo0Handler(FDCAN_HandleTypeDef& handle, NativeFdcanEventHandler handler) noexcept;
Status bindRxFifo1Handler(FDCAN_HandleTypeDef& handle, NativeFdcanEventHandler handler) noexcept;
Status bindTxEventHandler(FDCAN_HandleTypeDef& handle, NativeFdcanEventHandler handler) noexcept;
} // namespace bsp::platform::st::detail

namespace bsp {

template<class SeriesT, std::size_t PhysicalId>
struct Backend<platform::Stm32Hal, SeriesT, Peripheral::Fdcan, PhysicalId> {
    // 系列须与工程选择的 HAL 一致；在类定义处检查，避免错误绑定被延迟到函数调用时。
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
    using TxHeader = fdcan::FrameHeader;
    using RxHeader = fdcan::FrameHeader;
    using Handler = fdcan::Handler;
    using ErrorHandler = fdcan::ErrorHandler;
    static constexpr std::size_t max_payload_size = 64;

    Backend() = delete;

    // 格式、时序来自本实例的 HAL Init；过滤形式直接从硬件读回，不保存规则副本。
    // filters 由调用者提供，按全部标准槽、全部扩展槽排列，长度须等于分配槽数之和。
    [[nodiscard]] static Status readConfig(Configuration& config) noexcept {
        return platform::st::detail::readConfig(nativeHandle(), config);
    }

    // 从硬件读取原规则，只对变化的形式调用 HAL 写回，保留 ID、索引及接收目标。
    // format、timing 不读取、不比较。调用方保证首次准备已完成且当前已停止；
    // 不另查生命周期，不自动启停或重新初始化。
    [[nodiscard]] static Status writeConfig(const Configuration& config) noexcept {
        return platform::st::detail::writeConfig(nativeHandle(), config);
    }

    // HAL 初始化后、通知关闭时绑定非空处理函数。
    // 两个原生回调全部注册成功才替换处理函数；失败时调用方不得继续启动。
    [[nodiscard]] static Status bindErrorHandler(ErrorHandler handler) noexcept {
        if (handler == nullptr) return Status::error;
        const auto status = platform::st::detail::bindErrorHandler(
            nativeHandle(),
            [](FDCAN_HandleTypeDef* handle) {
                const auto flags = platform::st::detail::consumeError(*handle);
                // 首次绑定部分失败时，原生回调可能已注册，业务入口尚未保存。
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

    // HAL 初始化后、启动前绑定；仅在注册成功后替换原处理函数。
    // 直接转发该 FIFO 的已启用通知；默认只开启新报文/新事件。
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

    // 此接口绑定 TX Event 通知；事件 FIFO 的读取和释放由处理路径负责。
    [[nodiscard]] static Status bindTxEventHandler(Handler handler) noexcept {
        if (handler == nullptr) return Status::error;
        const auto status = platform::st::detail::bindTxEventHandler(
            nativeHandle(),
            [](FDCAN_HandleTypeDef*, std::uint32_t) { if (txEventHandler_) txEventHandler_(); });
        if (status == Status::ok) txEventHandler_ = handler;
        return status;
    }

    // 只映射 HAL 的当前累计普通错误码，不清除、不差分、不查询总线状态。
    [[nodiscard]] static fdcan::ErrorFlags getError() noexcept {
        return platform::st::detail::getError(nativeHandle());
    }

    // HAL 初始化和资源分配须已完成；首次准备过滤策略及通知，后续直接启动。
    // 不自动读取 Config；stop 不撤销准备，平台须保证期间不重新初始化或复位。
    [[nodiscard]] static Status start() noexcept {
        return platform::st::detail::start(nativeHandle(), prepared_);
    }
    [[nodiscard]] static Status stop() noexcept {
        return platform::st::detail::stop(nativeHandle());
    }

    // 控制器启动后，将帧提交到 TX FIFO；ok 表示硬件已接纳，不表示发送完成。
    // header.length 使用实际字节数；当前 HAL 按 4 字节读取载荷，
    // data 的可读空间须按载荷长度向上补齐至 4 字节。调用返回后可复用存储。
    [[nodiscard]] static Status transmit(const TxHeader& header, const std::uint8_t* data) noexcept {
        return platform::st::detail::transmit(nativeHandle(), header, data);
    }

    // location 选择 FIFO0 或 FIFO1；None 返回 error，不调用 HAL。
    // HAL 取出并释放接收槽，再转换公共帧头；载荷存储由用户提供，容量至少为 64 字节。
    [[nodiscard]] static Status receive(fdcan::RxLocation location, RxHeader& header, std::uint8_t* data) noexcept {
        return platform::st::detail::receive(nativeHandle(), location, header, data);
    }

    // 读取并释放进入本次调用时已有的发送事件；HAL 完成槽位确认，事件内容不保留。
    // 首次读取失败即返回；处理中新增的事件留待下次，不撤销已成功释放的事件。
    [[nodiscard]] static Status releaseTxEvents() noexcept {
        return platform::st::detail::releaseTxEvents(nativeHandle());
    }

    // 查询是当前状态，不预留槽位；发送空位不包括专用 Tx Buffer。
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
    // 每个物理实例独立记录两个钩子是否均已成功，不保存 HAL 状态或 Config 副本。
    inline static bool prepared_{false};
    inline static Handler rxFifo0Handler_{};
    inline static Handler rxFifo1Handler_{};
    inline static Handler txEventHandler_{};
    inline static ErrorHandler errorHandler_{};

    static FDCAN_HandleTypeDef& nativeHandle() noexcept {
        return platform::st::detail::fdcanHandle<PhysicalId>();
    }
};

} // namespace bsp

#endif // BSP_ST_FDCAN_ENABLED
