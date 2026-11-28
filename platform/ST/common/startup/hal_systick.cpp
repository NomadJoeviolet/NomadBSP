#if BSP_HAL_TIMEBASE_SYSTICK

#include "BSP/interface/core/startup.hpp"
#include <cstdint>
#include <st_hal.hpp>

extern "C" void BSP_GeneratedSysTickHandler(void);

namespace {
volatile bool suspended{};
volatile bool schedulerOwnsCounter{};
}

extern "C" HAL_StatusTypeDef HAL_InitTick(std::uint32_t priority) {
    // Once the kernel owns SysTick, HAL must not change its reload or priority.
    // Shared mode deliberately retains the current fixed 1 kHz time contract.
    if (schedulerOwnsCounter || uwTickFreq != HAL_TICK_FREQ_1KHZ ||
        priority >= (1UL << __NVIC_PRIO_BITS)) {
        return HAL_ERROR;
    }
    if (HAL_SYSTICK_Config(SystemCoreClock / 1000U) != 0U)
        return HAL_ERROR;
    HAL_NVIC_SetPriority(SysTick_IRQn, priority, 0U);
    uwTickPrio = priority;
    return HAL_OK;
}

extern "C" void BSP_PrepareHalSysTickForScheduler(void) {
    schedulerOwnsCounter = true;
    // The kernel sets its running flag before its native port configures IRQs.
    // Lower an early HAL priority now so a pending tick cannot bypass the
    // kernel's BASEPRI mask during that handoff window.
    constexpr std::uint32_t priority = (1UL << __NVIC_PRIO_BITS) - 1U;
    HAL_NVIC_SetPriority(SysTick_IRQn, priority, 0U);
    uwTickPrio = priority;
    __DSB();
    __ISB();
}

extern "C" void HAL_IncTick(void) {
    // HAL_SetTickFreq temporarily changes uwTickFreq before HAL_InitTick can
    // reject it. An interrupt in that window must still account for only 1 ms.
    uwTick = uwTick + 1U;
}

extern "C" void BSP_HalSysTick(void) {
    // Suspending the HAL time base suppresses the whole Cube handler, including
    // its USER CODE, just as masking its dedicated timer IRQ would have done.
    // The OS SysTick remains enabled and is dispatched separately by the port.
    if (!suspended)
        BSP_GeneratedSysTickHandler();
}

extern "C" void HAL_SuspendTick(void) {
    suspended = true;
}

extern "C" void HAL_ResumeTick(void) {
    suspended = false;
}

#endif
