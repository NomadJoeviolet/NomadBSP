#pragma once

#include "BSP/interface/core/compiler.hpp"

// STM32H723 内存区域放置宏：名称跟随本芯片链接脚本的 MEMORY 区域名。
// 内存布局以同目录 gcc/STM32H723XG_FLASH.ld 为唯一原型基准，其他工具链（如 armclang/*.sct）
// 须 1:1 对齐相同物理区域与初始化契约。未加宏的 .data/.bss 与堆栈默认位于 DTCMRAM。
//
// DTCMRAM 只能由 CPU 和 MDMA 访问；DMA1/DMA2 缓冲放 RAM_D1 或 RAM_D2，
// BDMA 缓冲放 RAM_D3。无初值段统一以 .bss. 开头，使 gcc 与 armclang 均原生生成 SHT_NOBITS（ZI）
// 并在编译期直接拦截误写非零初值。

// 复位时从 FLASH 拷贝到 ITCMRAM 执行（零等待取指）。
#define BSP_ITCMRAM_CODE  BSP_SECTION(".itcmram_code") BSP_NOINLINE
// 显式放入 DTCMRAM 已初始化数据段（复位时从 FLASH 拷贝）。
#define BSP_DTCMRAM_DATA  BSP_SECTION(".data.dtcmram")
// 复位时清零。
#define BSP_RAM_D1_BSS    BSP_SECTION(".bss.ram_d1")
// 复位时清零；按 32 字节缓存行对齐，便于 DMA 缓冲做 cache 维护。
#define BSP_RAM_D2_BSS    BSP_SECTION(".bss.ram_d2") BSP_ALIGNED(32)
// 复位时不初始化（软件复位后内容保留）。
#define BSP_RAM_D3_NOINIT BSP_SECTION(".bss.ram_d3_noinit")
