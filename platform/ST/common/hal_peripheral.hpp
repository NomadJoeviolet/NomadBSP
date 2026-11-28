#pragma once

#include <st_hal.hpp>

// HAL 模块已启用，且当前型号存在至少一个对应实例时，才提供该类后端。
// 这些宏只描述编译配置，不表示句柄已经定义、外设已经初始化或通信已经启动。
// 值始终为 0/1，使用处统一用 #if 判断，不作为外部可覆盖的配置开关。
#if defined(HAL_CAN_MODULE_ENABLED) && \
    (defined(CAN) || defined(CAN1) || defined(CAN2) || defined(CAN3))
#define BSP_ST_CAN_ENABLED 1
#else
#define BSP_ST_CAN_ENABLED 0
#endif

#if defined(HAL_FDCAN_MODULE_ENABLED) && \
    (defined(FDCAN1) || defined(FDCAN2) || defined(FDCAN3))
#define BSP_ST_FDCAN_ENABLED 1
#else
#define BSP_ST_FDCAN_ENABLED 0
#endif

// USART 与 UART 的普通异步实例共用 UART HAL；LPUART 不在本后端范围内。
#if defined(HAL_UART_MODULE_ENABLED) && \
    (defined(USART1) || defined(UART1) || defined(USART2) || defined(UART2) || \
     defined(USART3) || defined(UART3) || defined(USART4) || defined(UART4) || \
     defined(USART5) || defined(UART5) || defined(USART6) || defined(UART6) || \
     defined(USART7) || defined(UART7) || defined(USART8) || defined(UART8) || \
     defined(USART9) || defined(UART9) || defined(USART10) || defined(UART10) || \
     defined(USART11) || defined(UART11) || defined(USART12) || defined(UART12))
#define BSP_ST_UART_ENABLED 1
#else
#define BSP_ST_UART_ENABLED 0
#endif

#if BSP_ST_UART_ENABLED && defined(HAL_DMA_MODULE_ENABLED)
#define BSP_ST_UART_DMA_ENABLED 1
#else
#define BSP_ST_UART_DMA_ENABLED 0
#endif

// 同步时钟串口后端仅适用于具备 CK 引脚的 USARTx 实例（HAL_USART_MODULE_ENABLED），排除纯异步 UARTx。
#if defined(HAL_USART_MODULE_ENABLED) && \
    (defined(USART1) || defined(USART2) || defined(USART3) || defined(USART4) || \
     defined(USART5) || defined(USART6) || defined(USART7) || defined(USART8) || \
     defined(USART9) || defined(USART10) || defined(USART11) || defined(USART12))
#define BSP_ST_USRT_ENABLED 1
#else
#define BSP_ST_USRT_ENABLED 0
#endif

#if BSP_ST_USRT_ENABLED && defined(HAL_DMA_MODULE_ENABLED)
#define BSP_ST_USRT_DMA_ENABLED 1
#else
#define BSP_ST_USRT_DMA_ENABLED 0
#endif

#if defined(HAL_I2C_MODULE_ENABLED) && \
    (defined(I2C1) || defined(I2C2) || defined(I2C3) || \
     defined(I2C4) || defined(I2C5) || defined(I2C6))
#define BSP_ST_I2C_ENABLED 1
#else
#define BSP_ST_I2C_ENABLED 0
#endif

#if BSP_ST_I2C_ENABLED && defined(HAL_DMA_MODULE_ENABLED)
#define BSP_ST_I2C_DMA_ENABLED 1
#else
#define BSP_ST_I2C_DMA_ENABLED 0
#endif

#if defined(HAL_SPI_MODULE_ENABLED) && \
    (defined(SPI1) || defined(SPI2) || defined(SPI3) || \
     defined(SPI4) || defined(SPI5) || defined(SPI6))
#define BSP_ST_SPI_ENABLED 1
#else
#define BSP_ST_SPI_ENABLED 0
#endif

#if BSP_ST_SPI_ENABLED && defined(HAL_DMA_MODULE_ENABLED)
#define BSP_ST_SPI_DMA_ENABLED 1
#else
#define BSP_ST_SPI_DMA_ENABLED 0
#endif
