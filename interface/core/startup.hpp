#pragma once

namespace bsp {
// main 之前仅执行启动文件中的内存准备；这里原样执行板级核心初始化段。
void initCore() noexcept;
// 调度器启动后、全局 C++ 构造前，按板级顺序初始化外设。
void initPeripherals() noexcept;
} // namespace bsp

// 当板级时基与 RTOS 共享 SysTick 时由所选平台提供的可选桥接入口。
extern "C" {
void BSP_HalSysTick(void);
void BSP_PrepareHalSysTickForScheduler(void);
}
