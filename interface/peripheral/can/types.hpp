#pragma once

#include <cstdint>

namespace bsp::can {

// 经典 CAN 累计错误与总线状态位掩码；与 FDCAN/UART 完全独立，不共用类型。
enum class ErrorFlags : std::uint32_t {
    none = 0,
    error_warning = 1U << 0,
    error_passive = 1U << 1,
    bus_off = 1U << 2,
    stuff = 1U << 3,
    form = 1U << 4,
    ack = 1U << 5,
    bit_recessive = 1U << 6,
    bit_dominant = 1U << 7,
    crc = 1U << 8,
    overrun = 1U << 9,
    tx_arbitration_lost = 1U << 10,
    tx_error = 1U << 11,
    other = 1U << 31,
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

enum class IdType : std::uint8_t { standard, extended };
enum class FrameType : std::uint8_t { data, remote };
enum class RxLocation : std::uint8_t { None, FIFO0, FIFO1 };
enum class OperatingMode : std::uint8_t { normal, loopback, silent, silent_loopback };
enum class FilterType : std::uint8_t { mask, list };

struct BitTiming {
    std::uint16_t prescaler{1}; // 1..1024
    std::uint8_t time_seg1{1};  // 1..16 TQ
    std::uint8_t time_seg2{1};  // 1..8  TQ
    std::uint8_t sjw{1};        // 1..4  TQ
};

struct Config {
    OperatingMode mode{OperatingMode::normal};
    BitTiming timing{};
    bool auto_retransmission{true};
};

struct Filter {
    std::uint8_t index{0};
    IdType id_type{IdType::standard};
    FilterType type{FilterType::mask};
    RxLocation location{RxLocation::FIFO0}; // None 表示禁用该过滤器槽位
    std::uint32_t id1{0};
    std::uint32_t id2{0};
};

// 只描述经典 CAN 2.0A/2.0B 报文本身（0～8 字节）；不含 FD 格式字段，不携带 SDK 句柄。
struct FrameHeader {
    std::uint32_t id{};
    std::uint8_t length{};  // 实际字节数；远程帧表示请求的字节长度（0～8）。
    IdType id_type{IdType::standard};
    FrameType frame_type{FrameType::data};
};

// 经典 CAN 只支持 0～8 字节；不依赖厂商 SDK 或缓冲区。
[[nodiscard]] constexpr bool isValidCanFrame(const FrameHeader& header) noexcept {
    switch (header.id_type) {
    case IdType::standard: if (header.id > 0x7FFU) return false; break;
    case IdType::extended: if (header.id > 0x1FFFFFFFU) return false; break;
    default: return false;
    }
    return (header.frame_type == FrameType::data || header.frame_type == FrameType::remote) &&
           header.length <= 8U;
}

using Handler = void (*)();
using ErrorHandler = void (*)(ErrorFlags);

} // namespace bsp::can
