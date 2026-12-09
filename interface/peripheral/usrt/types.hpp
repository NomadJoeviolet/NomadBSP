#pragma once

#include <cstdint>

namespace bsp::usrt {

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
