#pragma once

#include <cstdint>

namespace bsp {

// 平台无关统一返回状态；enum class 不隐式转换为 bool，判断成功使用 status == Status::ok。
enum class Status : std::uint8_t { ok, error, busy, timeout };

// 逐字节/逐帧外设统一的硬件数据搬运模式。
enum class TransferMode : std::uint8_t {
    blocking,
    interrupt,
    dma,
};

} // namespace bsp
