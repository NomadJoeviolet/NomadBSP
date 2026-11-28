#pragma once

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <type_traits>
#include "BSP/interface/peripheral/backend.hpp"
#include "BSP/interface/peripheral/i2c/types.hpp"
#include "BSP/interface/types.hpp"

namespace bsp::i2c {

template<class T>
concept I2cConfigurationBackend = requires(Config& output) {
    requires T::peripheral == Peripheral::I2c;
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
    { T::busy() } noexcept -> std::same_as<bool>;
    { T::getError() } noexcept -> std::same_as<ErrorFlags>;
};

template<class T>
concept I2cBlockingBackend = I2cConfigurationBackend<T> && requires(
    Address address, AddressPolicy policy, std::uint16_t reg, RegisterAddressSize reg_size,
    const std::uint8_t* tx, std::uint8_t* rx,
    std::uint16_t size, std::uint32_t trials, std::uint32_t timeout) {
    { T::probeBlocking(address, trials, timeout) } noexcept -> std::same_as<bsp::Status>;
    { T::writeBlocking(address, tx, size, timeout, policy) } noexcept -> std::same_as<bsp::Status>;
    { T::readBlocking(address, rx, size, timeout, policy) } noexcept -> std::same_as<bsp::Status>;
    { T::writeRegisterBlocking(address, reg, reg_size, tx, size, timeout) } noexcept -> std::same_as<bsp::Status>;
    { T::readRegisterBlocking(address, reg, reg_size, rx, size, timeout) } noexcept -> std::same_as<bsp::Status>;
};

template<class T>
concept I2cInterruptBackend = I2cBlockingBackend<T> && T::interrupt_supported && requires(
    Address address, AddressPolicy policy, std::uint16_t reg, RegisterAddressSize reg_size,
    const std::uint8_t* tx, std::uint8_t* rx, std::uint16_t size,
    Handler handler, ErrorHandler error_handler) {
    { T::writeIT(address, tx, size, policy) } noexcept -> std::same_as<bsp::Status>;
    { T::readIT(address, rx, size, policy) } noexcept -> std::same_as<bsp::Status>;
    { T::writeRegisterIT(address, reg, reg_size, tx, size) } noexcept -> std::same_as<bsp::Status>;
    { T::readRegisterIT(address, reg, reg_size, rx, size) } noexcept -> std::same_as<bsp::Status>;
    { T::writeSequentialFirstIT(address, tx, size) } noexcept -> std::same_as<bsp::Status>;
    { T::readSequentialLastIT(address, rx, size) } noexcept -> std::same_as<bsp::Status>;
    { T::abortIT(address) } noexcept -> std::same_as<bsp::Status>;
    { T::bindCompleteHandler(handler) } noexcept -> std::same_as<bsp::Status>;
    { T::bindErrorHandler(error_handler) } noexcept -> std::same_as<bsp::Status>;
    { T::bindAbortHandler(handler) } noexcept -> std::same_as<bsp::Status>;
};

template<class T>
concept I2cDmaBackend = I2cInterruptBackend<T> && T::dma_supported && requires(
    Address address, AddressPolicy policy, std::uint16_t reg, RegisterAddressSize reg_size,
    const std::uint8_t* tx, std::uint8_t* rx, std::uint16_t size) {
    { T::writeDMA(address, tx, size, policy) } noexcept -> std::same_as<bsp::Status>;
    { T::readDMA(address, rx, size, policy) } noexcept -> std::same_as<bsp::Status>;
    { T::writeRegisterDMA(address, reg, reg_size, tx, size) } noexcept -> std::same_as<bsp::Status>;
    { T::readRegisterDMA(address, reg, reg_size, rx, size) } noexcept -> std::same_as<bsp::Status>;
    { T::writeSequentialFirstDMA(address, tx, size) } noexcept -> std::same_as<bsp::Status>;
    { T::readSequentialLastDMA(address, rx, size) } noexcept -> std::same_as<bsp::Status>;
};

} // namespace bsp::i2c
