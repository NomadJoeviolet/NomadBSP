#pragma once

#include "BSP/interface/core/compiler.hpp"

// STM32H723 内存区域放置宏：名称直接对应本芯片链接脚本的 MEMORY 区域名。
// 内存布局以同目录 gcc/STM32H723XG_FLASH.ld 为唯一原型基准，其他工具链（如 armclang/*.sct）
// 须 1:1 对齐相同物理区域与初始化契约。未加宏的 .data/.bss 与堆栈默认位于 DTCMRAM。
//
// 总线与 Cache 约束：
// - DTCMRAM（128 KB）只能由 CPU 和 MDMA 访问，零等待且不经过 D-Cache；
// - RAM_D1（320 KB）供大容量数据与 DMA1/DMA2 访问；
// - RAM_D2（32 KB）供 DMA1/DMA2 外设缓冲使用，默认按 32 字节 D-Cache 行对齐；
// - RAM_D3（16 KB）供 BDMA 外设缓冲及跨软复位状态留存使用。

// 复位时从 FLASH 拷贝到 ITCMRAM 执行（零等待取指）。
#define ITCMRAM_CODE   BSP_SECTION(".itcmram_code") BSP_NOINLINE

// 显式放入 DTCMRAM（复位时分别从 FLASH 拷贝初值或清零）。
#define DTCMRAM_DATA   BSP_SECTION(".data.dtcmram")
#define DTCMRAM_BSS    BSP_SECTION(".bss.dtcmram")

// 放入 320 KB AXI SRAM（复位时分别从 FLASH 拷贝初值或清零）。
#define RAM_D1_DATA    BSP_SECTION(".data.ram_d1")
#define RAM_D1_BSS     BSP_SECTION(".bss.ram_d1")

// 放入 32 KB D2 AHB SRAM（按 32 字节 Cache 行对齐，复位时按需开启时钟并初始化）。
#define RAM_D2_DATA    BSP_SECTION(".data.ram_d2") BSP_ALIGNED(32)
#define RAM_D2_BSS     BSP_SECTION(".bss.ram_d2")  BSP_ALIGNED(32)

// 放入 16 KB D3 SRAM4（_DATA/_BSS 按 32 字节对齐供 BDMA 使用；_NOINIT 跨软复位保留内容）。
#define RAM_D3_DATA    BSP_SECTION(".data.ram_d3") BSP_ALIGNED(32)
#define RAM_D3_BSS     BSP_SECTION(".bss.ram_d3")  BSP_ALIGNED(32)
#define RAM_D3_NOINIT  BSP_SECTION(".bss.ram_d3_noinit")
