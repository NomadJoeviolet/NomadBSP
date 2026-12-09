#pragma once

#include <cstdint>

namespace bsp::usrt {

enum class ClockPolarity : std::uint8_t { low, high };
enum class ClockPhase : std::uint8_t { first_edge, second_edge };

struct Config {
    std::uint32_t baud_rate{115200};
    ClockPolarity clock_polarity{ClockPolarity::low};
    ClockPhase clock_phase{ClockPhase::first_edge};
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
