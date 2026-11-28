#pragma once

#include <cstddef>

namespace bsp {
// 默认映射由所选平台提供；显式特化须在首次使用该端口前可见。
template<std::size_t LogicalId>
struct I2cPortTraits;
} // namespace bsp

#include <i2c_traits_platform.hpp>
