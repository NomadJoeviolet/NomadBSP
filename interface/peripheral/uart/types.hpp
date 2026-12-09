#pragma once

#include <cstdint>
#include <limits>

namespace bsp::uart {

enum class StopBits : std::uint8_t { one, two };
enum class Parity : std::uint8_t { none, even, odd };

// 固定 8 位有效数据字节（无校验对应硬件 8B，开启校验对应硬件 9B）；读写对称。
struct Config {
    std::uint32_t baud_rate{115200};
    StopBits stop_bits{StopBits::one};
    Parity parity{Parity::none};
};

enum class ErrorFlags : std::uint32_t {
    none = 0,
    parity = 1,
    noise = 2,
    framing = 4,
    overrun = 8,
    dma = 16,
    receiver_timeout = 32,
    other = 64,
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

enum class RxEventType : std::uint8_t { half, complete, idle };

// position 是本次缓冲区中的位置，不是相邻通知之间的新增字节数。
// 循环 DMA 可重复报告相同位置，回绕与重复通知由调用方处理。
struct RxEvent {
    RxEventType type{};
    std::uint16_t position{};
};

using Handler = void (*)();
using RxHandler = void (*)(RxEvent);
using ErrorHandler = void (*)(ErrorFlags);

inline constexpr std::uint32_t waitForever = std::numeric_limits<std::uint32_t>::max();

} // namespace bsp::uart
