#pragma once

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <type_traits>
#include "BSP/interface/peripheral/backend.hpp"
#include "BSP/interface/peripheral/uart/types.hpp"
#include "BSP/interface/types.hpp"

namespace bsp::uart {

// 按能力分层检查公共类型与操作；不依赖厂商 SDK，也不创建缓冲区或执行硬件操作。
template <class T>
concept UartConfigurationBackend = requires(const Config& input, Config& output) {
    requires T::peripheral == Peripheral::Uart;
    requires std::same_as<std::remove_cv_t<decltype(T::physical_resource)>, PhysicalResourceKey>;
    requires std::same_as<std::remove_cv_t<decltype(T::interrupt_supported)>, bool>;
    requires std::same_as<std::remove_cv_t<decltype(T::dma_supported)>, bool>;
    requires std::same_as<typename T::Status, bsp::Status>;
    requires std::same_as<typename T::Configuration, Config>;
    requires std::same_as<typename T::Handler, void (*)()>;
    requires std::same_as<typename T::RxHandler, void (*)(RxEvent)>;
    requires std::same_as<typename T::ErrorHandler, void (*)(ErrorFlags)>;
    typename std::integral_constant<std::size_t, T::max_transfer_size>;
    requires T::max_transfer_size > 0;

    { T::readConfig(output) } noexcept -> std::same_as<bsp::Status>;
    { T::writeConfig(input) } noexcept -> std::same_as<bsp::Status>;
    { T::txBusy() } noexcept -> std::same_as<bool>;
    { T::rxBusy() } noexcept -> std::same_as<bool>;
    { T::getError() } noexcept -> std::same_as<ErrorFlags>;
    { T::abortTransmit() } noexcept -> std::same_as<bsp::Status>;
    { T::abortReceive() } noexcept -> std::same_as<bsp::Status>;
    { T::abort() } noexcept -> std::same_as<bsp::Status>;
};

template <class T>
concept UartBlockingBackend = UartConfigurationBackend<T> && requires(
    const std::uint8_t* source, std::uint8_t* destination,
    std::uint16_t size, std::uint16_t& received, std::uint32_t timeout) {
    { T::transmitBlocking(source, size, timeout) } noexcept -> std::same_as<bsp::Status>;
    { T::receiveBlocking(destination, size, timeout) } noexcept -> std::same_as<bsp::Status>;
    { T::receiveToIdleBlocking(destination, size, received, timeout) } noexcept -> std::same_as<bsp::Status>;
};

template <class T>
concept UartInterruptBackend = UartBlockingBackend<T> && T::interrupt_supported && requires(
    const std::uint8_t* source, std::uint8_t* destination, std::uint16_t size,
    void (*handler)(), void (*rx_handler)(RxEvent), void (*error_handler)(ErrorFlags)) {
    { T::transmitIT(source, size) } noexcept -> std::same_as<bsp::Status>;
    { T::receiveIT(destination, size) } noexcept -> std::same_as<bsp::Status>;
    { T::receiveToIdleIT(destination, size) } noexcept -> std::same_as<bsp::Status>;
    { T::bindTxCompleteHandler(handler) } noexcept -> std::same_as<bsp::Status>;
    { T::bindRxCompleteHandler(rx_handler) } noexcept -> std::same_as<bsp::Status>;
    { T::bindRxHalfCompleteHandler(rx_handler) } noexcept -> std::same_as<bsp::Status>;
    { T::bindRxIdleHandler(rx_handler) } noexcept -> std::same_as<bsp::Status>;
    { T::bindErrorHandler(error_handler) } noexcept -> std::same_as<bsp::Status>;
};

template <class T>
concept UartDmaBackend = UartInterruptBackend<T> && T::dma_supported && requires(
    const std::uint8_t* source, std::uint8_t* destination, std::uint16_t size) {
    { T::transmitDMA(source, size) } noexcept -> std::same_as<bsp::Status>;
    { T::receiveDMA(destination, size) } noexcept -> std::same_as<bsp::Status>;
    { T::receiveToIdleDMA(destination, size) } noexcept -> std::same_as<bsp::Status>;
};

} // namespace bsp::uart
