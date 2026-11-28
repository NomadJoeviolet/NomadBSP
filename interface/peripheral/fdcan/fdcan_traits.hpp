#pragma once

#include <cstddef>

namespace bsp {
// 默认映射由所选平台提供；显式特化须在首次使用该端口前可见。
template<std::size_t LogicalId>
struct FdcanPortTraits;
} // namespace bsp

#include <fdcan_traits_platform.hpp>
