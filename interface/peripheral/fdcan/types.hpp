#pragma once

#include <cstdint>
#include <span>

namespace bsp::fdcan {

// 普通错误由 HAL 累计错误码映射；总线状态仅由状态变化通知报告。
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
// 接收位置由框架定义，平台负责转换为 HAL 常量；None 表示未选择或无效值。
enum class RxLocation : std::uint8_t { None, FIFO0, FIFO1 };

// 只描述报文本身；不携带 SDK 句柄、硬件槽号或过滤器信息。
struct FrameHeader {
    std::uint32_t id{};
    std::uint8_t length{};
    IdType id_type{IdType::standard};
    FrameType frame_type{FrameType::data};
    FrameFormat format{FrameFormat::classic};
};

// 公共报文的合法性与平台无关；发送缓存入队前和 Codec 转换时共用。
// 只检查帧本身，不检查控制器当前配置或数据指针。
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

// bitrate 单位为 bit/s；段 1、段 2 和 SJW 的单位为时间量子 TQ。
// 同步段固定为 1 TQ；平台结合实际输入时钟读回波特率，默认零值不代表有效配置。
struct BitTiming {
    std::uint32_t bitrate{};
    std::uint32_t time_seg1{};
    std::uint32_t time_seg2{};
    std::uint32_t sjw{};
};

// FDCAN 的范围过滤与经典 CAN 的列表过滤含义不同，彼此独立定义。
enum class FilterType { range, mask };

struct Timing {
    BitTiming nominal{};
    BitTiming data{};  // 仅 fd_brs 使用独立的数据阶段位时序。
};

struct Config {
    FrameFormat format{FrameFormat::classic};  // 只读回；writeConfig 不使用。
    Timing timing{};                          // 只读回；writeConfig 不使用。
    // readConfig 写入各条规则的形式，writeConfig 读取这些形式并按差异下发。
    // 借用调用者的数组，Config 不拥有存储。
    std::span<FilterType> filters{};
};

using Handler = void (*)();
using ErrorHandler = void (*)(ErrorFlags);

} // namespace bsp::fdcan
