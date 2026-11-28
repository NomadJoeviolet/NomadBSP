#include "BSP/interface/core/cpu.hpp"
#include <st_hal.hpp>

// board.cmake 的 CPU 元数据须与 CMSIS 设备头一致。
static_assert(__NVIC_PRIO_BITS == BSP_CPU_NVIC_PRIORITY_BITS,
              "CMSIS interrupt priority bits disagree with BSP CPU metadata");
#if defined(__ARM_FP)
#if !defined(__FPU_PRESENT) || (__FPU_PRESENT != 1U)
#error "Compiler enables hardware FPU, but CMSIS device header reports no FPU"
#endif
#endif

namespace bsp {
namespace {
std::uint32_t highResolutionHz{};
bool initialized{};
} // namespace

bool Cpu::initializeHighResolutionCounter() noexcept {
    if (initialized) return true;
    if (SystemCoreClock == 0U) return false;
#if defined(DWT) && defined(CoreDebug) && defined(DWT_CTRL_CYCCNTENA_Msk)
    // 架构具备 DWT 且硬件实现 CYCCNT 时启用周期计数；若无硬件实现（如 M0/M0+ 或裁剪核），
    // 保持 highResolutionHz = 0 并允许正常启动，由 OS Clock 平滑回退至系统 Tick。
    if ((DWT->CTRL & DWT_CTRL_NOCYCCNT_Msk) == 0U) {
        CoreDebug->DEMCR = CoreDebug->DEMCR | CoreDebug_DEMCR_TRCENA_Msk;
#if defined(__CORTEX_M) && (__CORTEX_M == 7U)
        DWT->LAR = 0xC5ACCE55UL;
#endif
        DWT->CYCCNT = 0U;
        DWT->CTRL = DWT->CTRL | DWT_CTRL_CYCCNTENA_Msk;
        __DSB();
        __ISB();
        const std::uint32_t first = DWT->CYCCNT;
        for (unsigned i = 0U; i < 64U; ++i) __NOP();
        if (static_cast<std::uint32_t>(DWT->CYCCNT) == first) return false;
        highResolutionHz = SystemCoreClock;
    }
#endif
    initialized = true;
    return true;
}

bool Cpu::hasHighResolutionCounter() noexcept {
    return highResolutionHz != 0U;
}

std::uint32_t Cpu::highResolutionCount() noexcept {
#if defined(DWT) && defined(DWT_CTRL_CYCCNTENA_Msk)
    return highResolutionHz != 0U ? static_cast<std::uint32_t>(DWT->CYCCNT) : 0U;
#else
    return 0U;
#endif
}

std::uint32_t Cpu::highResolutionFrequencyHz() noexcept { return highResolutionHz; }
std::uint32_t Cpu::clockHz() noexcept { return SystemCoreClock; }

bool Cpu::interruptsMasked() noexcept {
#if !defined(__ARM_ARCH_6M__) && !defined(__ARM_ARCH_8M_BASE__)
    return __get_PRIMASK() != 0U || __get_BASEPRI() != 0U || __get_FAULTMASK() != 0U;
#else
    return __get_PRIMASK() != 0U;
#endif
}

[[noreturn]] void Cpu::halt() noexcept {
    __disable_irq();
    for (;;) __NOP();
}
} // namespace bsp
