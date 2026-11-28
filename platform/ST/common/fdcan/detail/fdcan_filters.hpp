#pragma once

#include "BSP/platform/ST/common/hal_peripheral.hpp"

#if BSP_ST_FDCAN_ENABLED

#include <cstddef>
#include <cstdint>
#include "BSP/interface/types.hpp"

namespace bsp::platform::st::detail {

// HAL 没有过滤器读取接口。沿用句柄中已计算的起始地址，只读 Message RAM；
// 标准项占一个 32 位字，扩展项占两个字。五个系列的普通过滤项布局一致。
// index 由配置读写入口限制在已分配槽内，按标准项在前、扩展项在后排列。
inline Status readFdcanFilter(const FDCAN_HandleTypeDef& handle, std::size_t index,
                             FDCAN_FilterTypeDef& filter) noexcept {
    filter = {};
    if (index < handle.Init.StdFiltersNbr) {
        const auto* words = reinterpret_cast<const volatile std::uint32_t*>(
            static_cast<std::uintptr_t>(handle.msgRam.StandardFilterSA));
        const auto word = words[index];
        filter.IdType = FDCAN_STANDARD_ID;
        filter.FilterIndex = static_cast<std::uint32_t>(index);
        filter.FilterType = word >> 30U;
        filter.FilterConfig = (word >> 27U) & 0x7U;
        filter.FilterID1 = (word >> 16U) & 0x7FFU;
        filter.FilterID2 = word & 0x7FFU;
        // 标准项类型 3 表示禁用，不把它改成 range/mask 后意外启用。
        if (filter.FilterType == 3U) return Status::error;
    } else {
        index -= handle.Init.StdFiltersNbr;
        const auto* words = reinterpret_cast<const volatile std::uint32_t*>(
            static_cast<std::uintptr_t>(handle.msgRam.ExtendedFilterSA));
        const auto first = words[index * 2U];
        const auto second = words[index * 2U + 1U];
        filter.IdType = FDCAN_EXTENDED_ID;
        filter.FilterIndex = static_cast<std::uint32_t>(index);
        filter.FilterType = second >> 30U;
        filter.FilterConfig = first >> 29U;
        filter.FilterID1 = first & 0x1FFFFFFFU;
        filter.FilterID2 = second & 0x1FFFFFFFU;
    }
    // 目标编码 7 在 H7 表示专用 RxBuffer，在其余系列为保留值。
    // 两者均不能按普通 range/mask 规则解释；不依赖 H7 独有的 HAL 宏。
    constexpr std::uint32_t unsupported_destination = 7U;
    return filter.FilterConfig == unsupported_destination ? Status::error : Status::ok;
}

} // namespace bsp::platform::st::detail

#endif // BSP_ST_FDCAN_ENABLED
