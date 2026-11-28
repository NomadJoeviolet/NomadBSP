#pragma once

#include "BSP/platform/ST/common/hal_peripheral.hpp"

#if BSP_ST_FDCAN_ENABLED

// H7RS 采用固化 3 槽 SRAMCAN 布局与共享 CKDIV。
#include "BSP/platform/ST/common/fdcan/detail/fdcan_sramcan_platform.hpp"

#endif // BSP_ST_FDCAN_ENABLED
