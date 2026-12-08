# CubeMX 生成物只读接入。IOC 与全部生成物位于 BSP_GENERATED_DIR，只由 CubeMX 写入；
# 框架在构建目录中派生 bsp_init.c，并导出原生启动文件与链接脚本路径供 BOARD 模式回退复用。
if(NOT DEFINED BSP_CUBE_CORE_DIR)
    set(BSP_CUBE_CORE_DIR Core)
endif()

file(READ "${BSP_IOC_FILE}" bsp_ioc)
string(REPLACE "\r\n" "\n" bsp_ioc "${bsp_ioc}")
if(bsp_ioc MATCHES "(^|\n)(FREERTOS|CMSIS_RTOS|CMSIS_RTOS_V[12]|THREADX|rtos)\\."
        OR bsp_ioc MATCHES "(^|\n)Mcu\\.IP[0-9]+=(FREERTOS|CMSIS_RTOS|CMSIS_RTOS_V[12]|THREADX)($|\n)")
    message(FATAL_ERROR "Cube must generate hardware only; disable RTOS middleware in ${BSP_IOC_FILE}")
endif()

# IOC 缺省 TimeBaseIP 即 SysTick；若选中 TIMx 则同步导出实例编号，供定时器后端做编译期保留检查。
set(bsp_hal_timebase_systick 1)
set(bsp_hal_timebase_tim_id 0)
if(bsp_ioc MATCHES "(^|\n)NVIC\\.TimeBaseIP=([A-Za-z0-9_]+)($|\n)")
    set(bsp_timebase_ip "${CMAKE_MATCH_2}")
    if(NOT bsp_timebase_ip STREQUAL "SysTick")
        set(bsp_hal_timebase_systick 0)
        if(bsp_timebase_ip MATCHES "^TIM([0-9]+)$")
            set(bsp_hal_timebase_tim_id "${CMAKE_MATCH_1}")
        endif()
    endif()
endif()
set(BSP_HAL_TIMEBASE_SYSTICK ${bsp_hal_timebase_systick} CACHE INTERNAL "HAL SysTick selected by Cube IOC" FORCE)
set(BSP_HAL_TIMEBASE_TIM_ID ${bsp_hal_timebase_tim_id} CACHE INTERNAL "HAL TIM timebase ID selected by Cube IOC" FORCE)

file(GLOB bsp_cube_core_sources "${BSP_GENERATED_DIR}/${BSP_CUBE_CORE_DIR}/Src/*.c")
file(GLOB bsp_cube_irq_sources "${BSP_GENERATED_DIR}/${BSP_CUBE_CORE_DIR}/Src/*_it.c")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${BSP_IOC_FILE}" ${bsp_cube_core_sources})

# 扫描 Cube 生成源码中的顶层 HAL 句柄定义，导出平台中立的 BSP_*_AVAILABLE_MASK 供上层默认接管。
set(bsp_cube_handles_text "")
foreach(source IN LISTS bsp_cube_core_sources)
    file(READ "${source}" source_text)
    string(REGEX REPLACE "/\\*([^*]|\\*+[^*/])*\\*+/" " " source_text "${source_text}")
    string(REGEX REPLACE "//[^\r\n]*" " " source_text "${source_text}")
    string(APPEND bsp_cube_handles_text "\n${source_text}")
endforeach()

function(bsp_detect_handle_mask out_var handle_type handle_prefix max_id allow_bare_one)
    set(mask 0)
    foreach(id RANGE 1 ${max_id})
        set(pattern "(^|[;{}\r\n])[ \t]*${handle_type}[ \t\r\n]+${handle_prefix}${id}[ \t\r\n]*[;=]")
        if(allow_bare_one AND id EQUAL 1)
            set(pattern "(^|[;{}\r\n])[ \t]*${handle_type}[ \t\r\n]+${handle_prefix}1?[ \t\r\n]*[;=]")
        endif()
        if(bsp_cube_handles_text MATCHES "${pattern}")
            math(EXPR mask "${mask} | (1 << ${id})")
        endif()
    endforeach()
    set(${out_var} "${mask}u" PARENT_SCOPE)
endfunction()

bsp_detect_handle_mask(bsp_uart_available_mask UART_HandleTypeDef huart 12 OFF)
bsp_detect_handle_mask(bsp_usrt_available_mask USART_HandleTypeDef husart 12 OFF)
bsp_detect_handle_mask(bsp_spi_available_mask SPI_HandleTypeDef hspi 6 OFF)
bsp_detect_handle_mask(bsp_i2c_available_mask I2C_HandleTypeDef hi2c 6 OFF)
bsp_detect_handle_mask(bsp_can_available_mask CAN_HandleTypeDef hcan 3 ON)
bsp_detect_handle_mask(bsp_fdcan_available_mask FDCAN_HandleTypeDef hfdcan 3 OFF)

add_subdirectory("${BSP_GENERATED_DIR}/cmake/stm32cubemx" "${CMAKE_BINARY_DIR}/stm32cubemx")
target_compile_definitions(stm32cubemx INTERFACE
    BSP_HAL_TIMEBASE_SYSTICK=${bsp_hal_timebase_systick}
    BSP_HAL_TIMEBASE_TIM_ID=${bsp_hal_timebase_tim_id}
    BSP_UART_AVAILABLE_MASK=${bsp_uart_available_mask}
    BSP_USRT_AVAILABLE_MASK=${bsp_usrt_available_mask}
    BSP_SPI_AVAILABLE_MASK=${bsp_spi_available_mask}
    BSP_I2C_AVAILABLE_MASK=${bsp_i2c_available_mask}
    BSP_CAN_AVAILABLE_MASK=${bsp_can_available_mask}
    BSP_FDCAN_AVAILABLE_MASK=${bsp_fdcan_available_mask})

# Cube 默认可能生成空的 SVC_Handler / PendSV_Handler；若为空壳则自动改名避让 RTOS 强定义，
# 若包含用户代码则在配置期报错拦截。HAL 与 OS 共享 SysTick 时同步将 Cube 的 SysTick_Handler 改名桥接。
set(bsp_systick_fallback ${bsp_hal_timebase_systick})
foreach(source IN LISTS bsp_cube_irq_sources)
    file(READ "${source}" irq_text)
    string(REGEX REPLACE "/\\*([^*]|\\*+[^*/])*\\*+/" " " irq_clean "${irq_text}")
    string(REGEX REPLACE "//[^\r\n]*" " " irq_clean "${irq_clean}")

    set(irq_renames)
    foreach(rtos_handler IN ITEMS SVC_Handler PendSV_Handler)
        if(irq_clean MATCHES "(^|[^A-Za-z0-9_])void[ \t\r\n]+${rtos_handler}[ \t\r\n]*\\(([ \t\r\n]*void)?[ \t\r\n]*\\)")
            if(irq_clean MATCHES "(^|[^A-Za-z0-9_])void[ \t\r\n]+${rtos_handler}[ \t\r\n]*\\(([ \t\r\n]*void)?[ \t\r\n]*\\)[ \t\r\n]*\\{[ \t\r\n]*\\}")
                list(APPEND irq_renames "${rtos_handler}=BSP_UnusedGenerated${rtos_handler}")
            else()
                message(FATAL_ERROR
                    "Cube IRQ source '${source}' defines non-empty ${rtos_handler}; "
                    "remove custom code because the RTOS kernel owns ${rtos_handler}")
            endif()
        endif()
    endforeach()

    if(bsp_hal_timebase_systick)
        if(irq_clean MATCHES "(^|[^A-Za-z0-9_])void[ \t\r\n]+SysTick_Handler[ \t\r\n]*\\(")
            set(bsp_systick_fallback 0)
        endif()
        list(APPEND irq_renames "SysTick_Handler=BSP_GeneratedSysTickHandler")
    endif()

    if(irq_renames)
        set_property(SOURCE "${source}" TARGET_DIRECTORY ${CMAKE_PROJECT_NAME}
            APPEND PROPERTY COMPILE_DEFINITIONS ${irq_renames})
    endif()
endforeach()

# 框架接管 main 与启动：精确剔除 Cube 的 main.c 和启动文件（兼容生成在根目录或 Core/Startup/），
# 非 gcc 工具链额外剔除 Cube 为 newlib 生成的 syscalls.c / sysmem.c。
cmake_path(SET bsp_cube_main NORMALIZE "${BSP_GENERATED_DIR}/${BSP_CUBE_CORE_DIR}/Src/main.c")
set(bsp_cube_startup_candidates)
if(DEFINED BSP_CUBE_STARTUP_FILE)
    set(bsp_startup_names "${BSP_CUBE_STARTUP_FILE}")
else()
    set(bsp_startup_names "${BSP_DEVICE_STARTUP}.s" "${BSP_DEVICE_STARTUP}.S")
endif()
foreach(name IN LISTS bsp_startup_names)
    foreach(prefix IN ITEMS "${BSP_GENERATED_DIR}" "${BSP_GENERATED_DIR}/${BSP_CUBE_CORE_DIR}/Startup")
        cmake_path(SET candidate NORMALIZE "${prefix}/${name}")
        list(APPEND bsp_cube_startup_candidates "${candidate}")
    endforeach()
endforeach()

set(bsp_cube_gnu_runtime)
if(DEFINED FIRMWARE_COMPILER_FAMILY AND NOT FIRMWARE_COMPILER_FAMILY STREQUAL "gcc")
    foreach(name IN ITEMS syscalls.c sysmem.c)
        cmake_path(SET candidate NORMALIZE "${BSP_GENERATED_DIR}/${BSP_CUBE_CORE_DIR}/Src/${name}")
        list(APPEND bsp_cube_gnu_runtime "${candidate}")
    endforeach()
endif()

get_target_property(bsp_sources ${CMAKE_PROJECT_NAME} SOURCES)
set(bsp_kept_sources)
set(bsp_removed_main 0)
set(bsp_removed_startup 0)
foreach(source IN LISTS bsp_sources)
    cmake_path(SET normalized NORMALIZE "${source}")
    if(normalized STREQUAL bsp_cube_main)
        math(EXPR bsp_removed_main "${bsp_removed_main} + 1")
    elseif(normalized IN_LIST bsp_cube_startup_candidates)
        math(EXPR bsp_removed_startup "${bsp_removed_startup} + 1")
        set(bsp_cube_startup_file "${normalized}")
    elseif(NOT normalized IN_LIST bsp_cube_gnu_runtime)
        list(APPEND bsp_kept_sources "${source}")
    endif()
endforeach()
if(NOT bsp_removed_main EQUAL 1)
    message(FATAL_ERROR "Cube target expected exactly 1 main.c (${bsp_cube_main}), removed ${bsp_removed_main}")
endif()
if(NOT bsp_removed_startup EQUAL 1)
    message(FATAL_ERROR "Cube target expected exactly 1 startup file (${bsp_startup_names}), removed ${bsp_removed_startup}")
endif()
set_property(TARGET ${CMAKE_PROJECT_NAME} PROPERTY SOURCES "${bsp_kept_sources}")

set(bsp_init_source "${CMAKE_BINARY_DIR}/bsp/bsp_init.c")
add_custom_command(OUTPUT "${bsp_init_source}"
    COMMAND "${CMAKE_COMMAND}" "-DIN=${bsp_cube_main}" "-DOUT=${bsp_init_source}"
        "-DSYSTICK_FALLBACK=${bsp_systick_fallback}" -P "${CMAKE_CURRENT_LIST_DIR}/cube_split_main.cmake"
    DEPENDS "${bsp_cube_main}" "${CMAKE_CURRENT_LIST_DIR}/cube_split_main.cmake"
    COMMENT "Deriving bsp_init.c from Cube main.c"
    VERBATIM)
# 固件目标定义在根目录；派生规则经本目录的目标挂接。
add_custom_target(bsp_init DEPENDS "${bsp_init_source}")
add_dependencies(${CMAKE_PROJECT_NAME} bsp_init)
target_sources(${CMAKE_PROJECT_NAME} PRIVATE "${bsp_init_source}")

if(FIRMWARE_COMPILER_FAMILY STREQUAL "gcc")
    set(BSP_GENERATED_STARTUP_FILE "${bsp_cube_startup_file}")
    file(GLOB bsp_cube_flash_lds CONFIGURE_DEPENDS "${BSP_GENERATED_DIR}/*_FLASH.ld")
    list(LENGTH bsp_cube_flash_lds bsp_cube_flash_ld_count)
    if(EXISTS "${BSP_GENERATED_DIR}/${BSP_DEVICE_MEMORY_LAYOUT}.ld")
        set(BSP_GENERATED_LINKER_SCRIPT "${BSP_GENERATED_DIR}/${BSP_DEVICE_MEMORY_LAYOUT}.ld")
    elseif(bsp_cube_flash_ld_count EQUAL 1)
        set(BSP_GENERATED_LINKER_SCRIPT "${bsp_cube_flash_lds}")
    endif()
endif()
