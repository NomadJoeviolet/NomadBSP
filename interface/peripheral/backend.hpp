#pragma once

#include <cstddef>
#include <cstdint>

namespace bsp {

// 编译期后端契约类别，供 Backend 的第三个模板参数选择实现。
enum class Peripheral : std::uint8_t {
    Can,
    Usrt,
    Fdcan,
    Uart,
    I2c,
    Spi,
    Timer,
    Pwm,
    Encoder,
};

// 标识芯片上的真实物理控制器族；跨角色映射同一物理实例时产出相同的键以编译期检测冲突。
enum class PhysicalController : std::uint8_t {
    Can,
    Fdcan,
    Usart,
    Uart,
    I2c,
    Spi,
    Tim,
    CpuTimer,
    Epwm,
    Eqep,
};

struct PhysicalResourceKey {
    PhysicalController controller;
    std::size_t instance_id;

    constexpr bool operator==(const PhysicalResourceKey&) const noexcept = default;
};

// 平台后端主模板：按平台、系列、外设类别和物理编号选择驱动类型；仅声明，由平台对支持的组合提供特化。
template<class Platform, class Series, Peripheral Kind, std::size_t PhysicalId>
struct Backend;

} // namespace bsp
