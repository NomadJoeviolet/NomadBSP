#pragma once

#include <concepts>
#include <cstdint>

namespace bsp::spi {

template <class T>
concept Frame = std::same_as<T, std::uint8_t> || std::same_as<T, std::uint16_t>;

enum class FrameSize : std::uint8_t { unsupported = 0, eight_bit = 8, sixteen_bit = 16 };
enum class ClockPolarity : std::uint8_t { low, high };
enum class ClockPhase : std::uint8_t { first_edge, second_edge };

struct Config {
    FrameSize frame_size{FrameSize::eight_bit};
    ClockPolarity clock_polarity{ClockPolarity::low};
    ClockPhase clock_phase{ClockPhase::first_edge};
    std::uint16_t baud_prescaler{2};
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
