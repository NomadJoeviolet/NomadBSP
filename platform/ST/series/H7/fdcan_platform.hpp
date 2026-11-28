#pragma once

#include "BSP/platform/ST/common/hal_peripheral.hpp"

#if BSP_ST_FDCAN_ENABLED

// H7 采用可编程 Message RAM 布局与独立 FDCAN_CCU。
#include "BSP/platform/ST/common/fdcan/detail/fdcan_ccu_platform.hpp"

#endif // BSP_ST_FDCAN_ENABLED
