#pragma once

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <type_traits>
#include "BSP/interface/peripheral/backend.hpp"
#include "BSP/interface/peripheral/usrt/types.hpp"
#include "BSP/interface/types.hpp"

namespace bsp::usrt {

template <class T>
concept UsrtConfigurationBackend = requires(Config& output, const Config& input) {
    requires T::peripheral == Peripheral::Usrt;
    requires std::same_as<std::remove_cv_t<decltype(T::physical_resource)>, PhysicalResourceKey>;
    requires std::same_as<std::remove_cv_t<decltype(T::interrupt_supported)>, bool>;
    requires std::same_as<std::remove_cv_t<decltype(T::dma_supported)>, bool>;
    requires std::same_as<typename T::Status, bsp::Status>;
    requires std::same_as<typename T::Configuration, Config>;
    requires std::same_as<typename T::Handler, Handler>;
    requires std::same_as<typename T::ErrorHandler, ErrorHandler>;
    typename std::integral_constant<std::size_t, T::max_transfer_size>;
    requires T::max_transfer_size > 0;

    { T::readConfig(output) } noexcept -> std::same_as<bsp::Status>;
    { T::writeConfig(input) } noexcept -> std::same_as<bsp::Status>;
    { T::busy() } noexcept -> std::same_as<bool>;
    { T::getError() } noexcept -> std::same_as<ErrorFlags>;
    { T::abort() } noexcept -> std::same_as<bsp::Status>;
};

template <class T>
concept UsrtBlockingBackend = UsrtConfigurationBackend<T> && requires(
    const std::uint8_t* tx, std::uint8_t* rx, std::uint16_t size, std::uint32_t timeout) {
    { T::transmitBlocking(tx, size, timeout) } noexcept -> std::same_as<bsp::Status>;
    { T::receiveBlocking(rx, size, timeout) } noexcept -> std::same_as<bsp::Status>;
    { T::exchangeBlocking(tx, rx, size, timeout) } noexcept -> std::same_as<bsp::Status>;
};

template <class T>
concept UsrtInterruptBackend = UsrtBlockingBackend<T> && T::interrupt_supported && requires(
    const std::uint8_t* tx, std::uint8_t* rx, std::uint16_t size,
    Handler handler, ErrorHandler error_handler) {
    { T::transmitIT(tx, size) } noexcept -> std::same_as<bsp::Status>;
    { T::receiveIT(rx, size) } noexcept -> std::same_as<bsp::Status>;
    { T::exchangeIT(tx, rx, size) } noexcept -> std::same_as<bsp::Status>;
    { T::bindCompleteHandler(handler) } noexcept -> std::same_as<bsp::Status>;
    { T::bindErrorHandler(error_handler) } noexcept -> std::same_as<bsp::Status>;
};

template <class T>
concept UsrtDmaBackend = UsrtInterruptBackend<T> && T::dma_supported && requires(
    const std::uint8_t* tx, std::uint8_t* rx, std::uint16_t size) {
    { T::transmitDMA(tx, size) } noexcept -> std::same_as<bsp::Status>;
    { T::receiveDMA(rx, size) } noexcept -> std::same_as<bsp::Status>;
    { T::exchangeDMA(tx, rx, size) } noexcept -> std::same_as<bsp::Status>;
};

} // namespace bsp::usrt
