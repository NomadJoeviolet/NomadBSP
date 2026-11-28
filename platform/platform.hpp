#pragma once

namespace bsp::platform {
// 平台标签只表达使用 STM32 HAL；系列由 Backend 的 Series 参数单独指定。
// 标签参与编译期类型选择，不存放状态，也不需要创建对象。
struct Stm32Hal {};
}
