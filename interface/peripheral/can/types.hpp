#pragma once

#include <cstdint>
#include <span>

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

// 只描述经典 CAN 2.0A/2.0B 报文本身（0～8 字节）；不含 FD 格式字段，不携带 SDK 句柄。
struct FrameHeader {
    std::uint32_t id{};
    std::uint8_t length{};  // 实际字节数；远程帧表示请求的字节长度（0～8）。
    IdType id_type{IdType::standard};
    FrameType frame_type{FrameType::data};
};

// 经典 CAN 只支持 0～8 字节；不依赖 HAL 或缓冲区。
[[nodiscard]] constexpr bool isValidCanFrame(const FrameHeader& header) noexcept {
    switch (header.id_type) {
    case IdType::standard: if (header.id > 0x7FFU) return false; break;
    case IdType::extended: if (header.id > 0x1FFFFFFFU) return false; break;
    default: return false;
    }
    return (header.frame_type == FrameType::data || header.frame_type == FrameType::remote) &&
           header.length <= 8U;
}

// bitrate 单位为 bit/s；段 1、段 2 和 SJW 的单位为时间量子 TQ。
// 同步段固定为 1 TQ；平台结合实际输入时钟读回波特率，默认零值不代表有效配置。
struct BitTiming {
    std::uint32_t bitrate{};
    std::uint32_t time_seg1{};
    std::uint32_t time_seg2{};
    std::uint32_t sjw{};
};

// 只描述过滤形式；平台从硬件读取完整规则，修改形式时保留其 ID 和接收目标。
enum class FilterType { mask, list };

struct Config {
    BitTiming timing{};  // 只供 readConfig 输出，writeConfig 不使用。
    // 每项对应本实例拥有的一个过滤器组，按硬件编号升序，包含禁用的组。
    // 借用调用者的数组，Config 不拥有存储。
    std::span<FilterType> filters{};
};

using Handler = void (*)();
using ErrorHandler = void (*)(ErrorFlags);

} // namespace bsp::can
