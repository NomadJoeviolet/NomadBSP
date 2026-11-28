#pragma once

#include <cstdint>
#include <optional>

namespace bsp::i2c {

enum class AddressMode : std::uint8_t { seven_bit, ten_bit };

// 始终保存未移位的真实从机地址（7-bit: 0x00..0x7F；10-bit: 0x000..0x3FF）。
struct Address {
    AddressMode mode{AddressMode::seven_bit};
    std::uint16_t value{};

    [[nodiscard]] static constexpr std::optional<Address> sevenBit(std::uint16_t raw) noexcept {
        return raw <= 0x7Fu ? std::optional<Address>{{AddressMode::seven_bit, raw}} : std::nullopt;
    }
    [[nodiscard]] static constexpr std::optional<Address> tenBit(std::uint16_t raw) noexcept {
        return raw <= 0x3FFu ? std::optional<Address>{{AddressMode::ten_bit, raw}} : std::nullopt;
    }
    [[nodiscard]] constexpr bool isValid() const noexcept {
        return mode == AddressMode::seven_bit ? (value <= 0x7Fu) : (value <= 0x3FFu);
    }
    [[nodiscard]] constexpr bool isReserved7Bit() const noexcept {
        return mode == AddressMode::seven_bit && (value <= 0x07u || value >= 0x78u);
    }
    constexpr bool operator==(const Address&) const noexcept = default;
};

enum class AddressPolicy : std::uint8_t { standard_only, allow_reserved };
enum class RegisterAddressSize : std::uint8_t { eight_bit = 1, sixteen_bit = 2 };
enum class SpeedSource : std::uint8_t { unknown, configured_nominal };

struct Config {
    AddressMode addressing_mode{AddressMode::seven_bit};
    std::uint16_t own_address1{};
    bool slave_clock_stretching{true};
    bool general_call_enabled{false};
    SpeedSource speed_source{SpeedSource::unknown};
    std::uint32_t nominal_bus_hz{};
};

enum class ErrorFlags : std::uint32_t {
    none             = 0u,
    nack             = 1u << 0,
    arbitration_lost = 1u << 1,
    bus_error        = 1u << 2,
    overrun          = 1u << 3,
    dma              = 1u << 4,
    hardware_timeout = 1u << 5,
    size_error       = 1u << 6,
    other            = 1u << 31,
};

[[nodiscard]] constexpr ErrorFlags operator|(ErrorFlags left, ErrorFlags right) noexcept {
    return static_cast<ErrorFlags>(static_cast<std::uint32_t>(left) | static_cast<std::uint32_t>(right));
}
[[nodiscard]] constexpr ErrorFlags operator&(ErrorFlags left, ErrorFlags right) noexcept {
    return static_cast<ErrorFlags>(static_cast<std::uint32_t>(left) & static_cast<std::uint32_t>(right));
}
constexpr ErrorFlags& operator|=(ErrorFlags& left, ErrorFlags right) noexcept {
    return left = left | right;
}

using Handler = void (*)();
using ErrorHandler = void (*)(ErrorFlags);

} // namespace bsp::i2c
