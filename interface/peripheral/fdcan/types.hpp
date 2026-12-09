#pragma once

#include <cstdint>

namespace bsp::fdcan {

// 普通错误由底层累计错误码映射；总线状态仅由状态变化通知报告。
enum class ErrorFlags : std::uint32_t {
    none = 0,
    ram_access = 1U << 0,
    ram_watchdog = 1U << 1,
    arbitration_protocol = 1U << 2,
    data_protocol = 1U << 3,
    error_log_overflow = 1U << 4,
    reserved_address = 1U << 5,
    bus_off = 1U << 6,
    warning = 1U << 7,
    passive = 1U << 8,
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
// classic 为经典帧，fd 为不切换速率的 FD 帧，fd_brs 为启用速率切换的 FD 帧。
enum class FrameFormat : std::uint8_t { classic, fd, fd_brs };
// 接收位置由框架定义，平台负责转换为底层常量；None 表示未选择或无效值。
enum class RxLocation : std::uint8_t { None, FIFO0, FIFO1 };
enum class OperatingMode : std::uint8_t {
    normal,
    restricted,
    bus_monitoring,
    internal_loopback,
    external_loopback,
};
enum class FilterType : std::uint8_t { range, dual, mask };

struct BitTiming {
    std::uint16_t prescaler{1};
    std::uint16_t time_seg1{2};
    std::uint8_t time_seg2{2};
    std::uint8_t sjw{1};
};

struct Config {
    OperatingMode mode{OperatingMode::normal};
    FrameFormat frame_format{FrameFormat::classic};
    BitTiming nominal_timing{};
    BitTiming data_timing{};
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

// 只描述报文本身；不携带 SDK 句柄、硬件槽号或过滤器信息。
struct FrameHeader {
    std::uint32_t id{};
    std::uint8_t length{};
    IdType id_type{IdType::standard};
    FrameType frame_type{FrameType::data};
    FrameFormat format{FrameFormat::classic};
};

// 公共报文的合法性与平台无关；发送缓存入队前和 Codec 转换时共用。
[[nodiscard]] constexpr bool isValidFdcanFrame(const FrameHeader& header) noexcept {
    switch (header.id_type) {
    case IdType::standard: if (header.id > 0x7FFU) return false; break;
    case IdType::extended: if (header.id > 0x1FFFFFFFU) return false; break;
    default: return false;
    }
    if (header.frame_type != FrameType::data && header.frame_type != FrameType::remote) return false;

    switch (header.format) {
    case FrameFormat::classic: return header.length <= 8;
    case FrameFormat::fd:
    case FrameFormat::fd_brs:
        if (header.frame_type != FrameType::data) return false;
        if (header.length <= 8) return true;
        switch (header.length) {
        case 12: case 16: case 20: case 24: case 32: case 48: case 64: return true;
        default: return false;
        }
    default: return false;
    }
}

using Handler = void (*)();
using ErrorHandler = void (*)(ErrorFlags);

} // namespace bsp::fdcan
