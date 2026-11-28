#pragma once

// BSP 跨工具链属性原语：当前支持 GNU / Clang（含 Arm Compiler 6 armclang），预留 IAR 扩展点。
#if defined(__GNUC__) || defined(__clang__)
#define BSP_WEAK            __attribute__((weak))
#define BSP_NOINLINE        __attribute__((noinline))
#define BSP_ALIGNED(bytes)  __attribute__((aligned(bytes)))
#define BSP_SECTION(name)   __attribute__((section(name)))
#elif defined(__ICCARM__)
#define BSP_STR_IMPL(x)     #x
#define BSP_PRAGMA(x)       _Pragma(BSP_STR_IMPL(x))
#define BSP_WEAK            __weak
#define BSP_NOINLINE        _Pragma("optimize=no_inline")
#define BSP_ALIGNED(bytes)  BSP_PRAGMA(data_alignment=bytes)
#define BSP_SECTION(name)   BSP_PRAGMA(location=name)
#else
#error "Unsupported compiler for BSP attributes"
#endif
