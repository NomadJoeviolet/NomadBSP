#pragma once

#include <cstdint>

namespace bsp {
class Cpu final {
public:
    static bool initializeHighResolutionCounter() noexcept;
    static bool hasHighResolutionCounter() noexcept;
    static std::uint32_t highResolutionCount() noexcept;
    static std::uint32_t highResolutionFrequencyHz() noexcept;
    static std::uint32_t clockHz() noexcept;
    // 当前是否有任何中断屏蔽生效（PRIMASK 及内核支持的 BASEPRI/FAULTMASK）。
    static bool interruptsMasked() noexcept;
    [[noreturn]] static void halt() noexcept;
};
} // namespace bsp
