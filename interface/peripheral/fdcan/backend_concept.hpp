#pragma once

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <type_traits>
#include "BSP/interface/peripheral/backend.hpp"
#include "BSP/interface/peripheral/fdcan/types.hpp"
#include "BSP/interface/types.hpp"

namespace bsp::fdcan {

// FDCAN 后端统一检查类型、回调绑定、配置读写、启停及收发查询接口；公共概念不依赖 HAL。
// 按外设类别和配置类型与 CAN 区分；requires 不执行硬件操作。
template<class T>
concept FdcanConfigurationBackend = requires(
    const Config& input, Config& output,
    const FrameHeader& tx, FrameHeader& rx,
    const std::uint8_t* source, std::uint8_t* destination,
    RxLocation location, Handler handler, ErrorHandler error_handler) {
    requires T::peripheral == Peripheral::Fdcan;
    requires std::same_as<std::remove_cv_t<decltype(T::physical_resource)>, PhysicalResourceKey>;
    requires std::same_as<typename T::Status, bsp::Status>;
    requires std::same_as<typename T::Configuration, Config>;
    requires std::same_as<typename T::TxHeader, FrameHeader>;
    requires std::same_as<typename T::RxHeader, FrameHeader>;
    requires std::same_as<typename T::Handler, Handler>;
    requires std::same_as<typename T::ErrorHandler, ErrorHandler>;
    typename std::integral_constant<std::size_t, T::max_payload_size>;
    requires T::max_payload_size > 0;

    { T::readConfig(output) } noexcept -> std::same_as<bsp::Status>;
    { T::writeConfig(input) } noexcept -> std::same_as<bsp::Status>;
    { T::start() } noexcept -> std::same_as<bsp::Status>;
    { T::stop() } noexcept -> std::same_as<bsp::Status>;
    { T::bindRxFifo0Handler(handler) } noexcept -> std::same_as<bsp::Status>;
    { T::bindRxFifo1Handler(handler) } noexcept -> std::same_as<bsp::Status>;
    { T::bindTxEventHandler(handler) } noexcept -> std::same_as<bsp::Status>;
    { T::bindErrorHandler(error_handler) } noexcept -> std::same_as<bsp::Status>;
    { T::getError() } noexcept -> std::same_as<ErrorFlags>;

    // 使用统一帧头；容量在编译期确定，查询数量均以帧/槽位为单位。
    { T::transmit(tx, source) } noexcept -> std::same_as<bsp::Status>;
    { T::receive(location, rx, destination) } noexcept -> std::same_as<bsp::Status>;
    { T::releaseTxEvents() } noexcept -> std::same_as<bsp::Status>;
    { T::txFree() } noexcept -> std::same_as<std::uint32_t>;
    { T::rxPending(location) } noexcept -> std::same_as<std::uint32_t>;
    { T::rxFree(location) } noexcept -> std::same_as<std::uint32_t>;
};

} // namespace bsp::fdcan
