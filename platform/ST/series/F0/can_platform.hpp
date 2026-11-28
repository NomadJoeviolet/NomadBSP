#pragma once

#include "BSP/platform/ST/common/hal_peripheral.hpp"

#if BSP_ST_CAN_ENABLED

// 本系列的 bxCAN 使用公用时钟、FIFO 容量和过滤器适配。
#include "BSP/platform/ST/common/can/detail/can_platform.hpp"

#endif // BSP_ST_CAN_ENABLED
