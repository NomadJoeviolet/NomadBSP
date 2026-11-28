#pragma once

#include <concepts>
#include <cstdint>

namespace bsp::spi {

template<class T>
concept Frame = std::same_as<T, std::uint8_t> || std::same_as<T, std::uint16_t>;

enum class Role : std::uint8_t { master, slave };
enum class Direction : std::uint8_t { full_duplex, simplex_tx, simplex_rx, half_duplex };
enum class FrameSize : std::uint8_t { unsupported = 0, eight_bit = 8, sixteen_bit = 16 };
enum class ClockPolarity : std::uint8_t { low, high };
enum class ClockPhase : std::uint8_t { first_edge, second_edge };
enum class BitOrder : std::uint8_t { msb_first, lsb_first };
enum class NssMode : std::uint8_t { soft, hard_output, hard_input };
enum class SpeedSource : std::uint8_t { unknown, derived_sck_hz };

struct Config {
    Role role{Role::master};
    Direction direction{Direction::full_duplex};
    FrameSize frame_size{FrameSize::eight_bit};
    ClockPolarity clock_polarity{ClockPolarity::low};
    ClockPhase clock_phase{ClockPhase::first_edge};
    BitOrder bit_order{BitOrder::msb_first};
    NssMode nss_mode{NssMode::soft};
    std::uint16_t baud_prescaler{};
    bool ti_mode{false};
    bool crc_enabled{false};
    bool keep_io_state{true};
    SpeedSource speed_source{SpeedSource::unknown};
    std::uint32_t nominal_sck_hz{};
};

enum class ErrorFlags : std::uint32_t {
    none         = 0u,
    mode_fault   = 1u << 0,
    crc          = 1u << 1,
    overrun      = 1u << 2,
    frame_format = 1u << 3,
    dma          = 1u << 4,
    underrun     = 1u << 5,
    abort        = 1u << 6,
    other        = 1u << 31,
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

} // namespace bsp::spi
