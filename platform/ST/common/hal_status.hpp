#pragma once

#include <st_hal.hpp>
#include "BSP/interface/types.hpp"

namespace bsp::platform::st::detail {
// 保留 HAL 的四种返回含义；所有 ST 外设共用这一处转换。
constexpr Status statusOf(HAL_StatusTypeDef status) noexcept {
    switch (status) {
    case HAL_OK: return Status::ok;
    case HAL_ERROR: return Status::error;
    case HAL_BUSY: return Status::busy;
    case HAL_TIMEOUT: return Status::timeout;
    }
    return Status::error;
}
}
