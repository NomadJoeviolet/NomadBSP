#pragma once

#include <cstdint>

namespace bsp::usrt {

enum class StopBits : std::uint8_t { half, one, one_and_half, two };
enum class Parity : std::uint8_t { none, even, odd };
enum class Direction : std::uint8_t { rx, tx, tx_rx };
enum class ClockPolarity : std::uint8_t { low, high };
enum class ClockPhase : std::uint8_t { first_edge, second_edge };
enum class LastBitClock : std::uint8_t { disable, enable };

struct Config {
    std::uint32_t baud_rate{};
    std::uint8_t data_bits{};
    StopBits stop_bits{StopBits::one};
    Parity parity{Parity::none};
    Direction direction{Direction::tx_rx};
    ClockPolarity clock_polarity{ClockPolarity::low};
    ClockPhase clock_phase{ClockPhase::first_edge};
    LastBitClock last_bit_clock{LastBitClock::disable};
};

enum class ErrorFlags : std::uint32_t {
    none     = 0u,
    parity   = 1u << 0,
    noise    = 1u << 1,
    framing  = 1u << 2,
    overrun  = 1u << 3,
    underrun = 1u << 4,
    dma      = 1u << 5,
    other    = 1u << 31,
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

} // namespace bsp::usrt
