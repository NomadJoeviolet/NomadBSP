#pragma once

#include "BSP/interface/core/compiler.hpp"

// STM32G474 内存区域放置宏：名称直接对应本芯片链接脚本的 MEMORY 区域名。
// 内存布局以同目录 gcc/STM32G474CB_FLASH.ld 为原型基准：
// - 默认 .data/.bss 与堆栈位于 96 KB 连续 SRAM1+SRAM2（0x20000000，CPU 与 DMA1/DMA2 均可访问）；
// - CCMRAM（32 KB Routine Booster，0x10000000）支持零等待取指与紧耦合数据，仅限 CPU 访问。

// 放入 32 KB CCMRAM（仅 CPU 访问，不可用于外设 DMA）。
#define CCMRAM_CODE    BSP_SECTION(".ccmram_code") BSP_NOINLINE
#define CCMRAM_DATA    BSP_SECTION(".data.ccmram")
#define CCMRAM_BSS     BSP_SECTION(".bss.ccmram")

// 显式放入 96 KB 主 SRAM（可供外设 DMA 访问；_NOINIT 在软件复位后保留内容）。
#define RAM_DATA       BSP_SECTION(".data.ram")
#define RAM_BSS        BSP_SECTION(".bss.ram")
#define RAM_NOINIT     BSP_SECTION(".bss.ram_noinit")
