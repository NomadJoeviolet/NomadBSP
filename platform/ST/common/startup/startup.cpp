#include "BSP/interface/core/startup.hpp"

extern "C" {
void BSP_GeneratedCoreInit(void);
void BSP_GeneratedPeripheralsInit(void);
void BSP_SkipEarlyCxxInit(void) {}
}

namespace bsp {
void initCore() noexcept { BSP_GeneratedCoreInit(); }
void initPeripherals() noexcept { BSP_GeneratedPeripheralsInit(); }
} // namespace bsp
