#pragma once

#include "BSP/interface/core/compiler.hpp"
#include "BSP/interface/core/startup.hpp"
#include "BSP/interface/types.hpp"

// BSP 汇总入口：引入通信接口和当前平台的默认端口绑定。
// 具体端口由使用处实例化并检查，不在这里要求某块板子的全部外设。
#include "BSP/interface/peripheral/can/backend_concept.hpp"
#include "BSP/interface/peripheral/can/can_traits.hpp"
#include "BSP/interface/peripheral/fdcan/backend_concept.hpp"
#include "BSP/interface/peripheral/fdcan/fdcan_traits.hpp"
#include "BSP/interface/peripheral/i2c/backend_concept.hpp"
#include "BSP/interface/peripheral/i2c/i2c_traits.hpp"
#include "BSP/interface/peripheral/spi/backend_concept.hpp"
#include "BSP/interface/peripheral/spi/spi_traits.hpp"
#include "BSP/interface/peripheral/uart/backend_concept.hpp"
#include "BSP/interface/peripheral/uart/uart_traits.hpp"
#include "BSP/interface/peripheral/usrt/backend_concept.hpp"
#include "BSP/interface/peripheral/usrt/usrt_traits.hpp"
#ifdef BSP_HAS_MEMORY_HPP
#include <memory.hpp>
#endif
