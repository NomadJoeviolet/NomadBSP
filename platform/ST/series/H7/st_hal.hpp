#pragma once

#include "BSP/platform/ST/series/series.hpp"
#include "stm32h7xx_hal.h"

namespace bsp::platform::st::detail {
// CMake 只加入一个系列目录；Backend 的 Series 必须与这里选中的 HAL 一致。
using ActiveSeries = series::H7;
}
