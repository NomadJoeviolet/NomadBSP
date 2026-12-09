#pragma once

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <type_traits>
#include "BSP/interface/peripheral/backend.hpp"
#include "BSP/interface/peripheral/spi/types.hpp"
#include "BSP/interface/types.hpp"

namespace bsp::spi {

template <class T>
concept SpiConfigurationBackend = requires(Config& output, const Config& input) {
    requires T::peripheral == Peripheral::Spi;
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
concept SpiBlockingBackend = SpiConfigurationBackend<T> && requires(
    const std::uint8_t* tx8, std::uint8_t* rx8,
    const std::uint16_t* tx16, std::uint16_t* rx16,
    std::uint16_t count, std::uint32_t timeout) {
    { T::template transmitBlocking<std::uint8_t>(tx8, count, timeout) } noexcept -> std::same_as<bsp::Status>;
    { T::template receiveBlocking<std::uint8_t>(rx8, count, timeout) } noexcept -> std::same_as<bsp::Status>;
    { T::template exchangeBlocking<std::uint8_t>(tx8, rx8, count, timeout) } noexcept -> std::same_as<bsp::Status>;
    { T::template transmitBlocking<std::uint16_t>(tx16, count, timeout) } noexcept -> std::same_as<bsp::Status>;
    { T::template receiveBlocking<std::uint16_t>(rx16, count, timeout) } noexcept -> std::same_as<bsp::Status>;
    { T::template exchangeBlocking<std::uint16_t>(tx16, rx16, count, timeout) } noexcept -> std::same_as<bsp::Status>;
};

template <class T>
concept SpiInterruptBackend = SpiBlockingBackend<T> && T::interrupt_supported && requires(
    const std::uint8_t* tx8, std::uint8_t* rx8,
    const std::uint16_t* tx16, std::uint16_t* rx16,
    std::uint16_t count, Handler handler, ErrorHandler error_handler) {
    { T::template transmitIT<std::uint8_t>(tx8, count) } noexcept -> std::same_as<bsp::Status>;
    { T::template receiveIT<std::uint8_t>(rx8, count) } noexcept -> std::same_as<bsp::Status>;
    { T::template exchangeIT<std::uint8_t>(tx8, rx8, count) } noexcept -> std::same_as<bsp::Status>;
    { T::template transmitIT<std::uint16_t>(tx16, count) } noexcept -> std::same_as<bsp::Status>;
    { T::template receiveIT<std::uint16_t>(rx16, count) } noexcept -> std::same_as<bsp::Status>;
    { T::template exchangeIT<std::uint16_t>(tx16, rx16, count) } noexcept -> std::same_as<bsp::Status>;
    { T::bindCompleteHandler(handler) } noexcept -> std::same_as<bsp::Status>;
    { T::bindErrorHandler(error_handler) } noexcept -> std::same_as<bsp::Status>;
};

template <class T>
concept SpiDmaBackend = SpiInterruptBackend<T> && T::dma_supported && requires(
    const std::uint8_t* tx8, std::uint8_t* rx8,
    const std::uint16_t* tx16, std::uint16_t* rx16,
    std::uint16_t count) {
    { T::template transmitDMA<std::uint8_t>(tx8, count) } noexcept -> std::same_as<bsp::Status>;
    { T::template receiveDMA<std::uint8_t>(rx8, count) } noexcept -> std::same_as<bsp::Status>;
    { T::template exchangeDMA<std::uint8_t>(tx8, rx8, count) } noexcept -> std::same_as<bsp::Status>;
    { T::template transmitDMA<std::uint16_t>(tx16, count) } noexcept -> std::same_as<bsp::Status>;
    { T::template receiveDMA<std::uint16_t>(rx16, count) } noexcept -> std::same_as<bsp::Status>;
    { T::template exchangeDMA<std::uint16_t>(tx16, rx16, count) } noexcept -> std::same_as<bsp::Status>;
};

} // namespace bsp::spi
