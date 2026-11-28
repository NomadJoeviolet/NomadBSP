set(bsp_series_dir "${CMAKE_CURRENT_SOURCE_DIR}/series/${BSP_SERIES}")
if(NOT EXISTS "${bsp_series_dir}/st_hal.hpp")
    message(FATAL_ERROR "STM32 HAL series is not supported: ${BSP_SERIES}")
endif()
cmake_path(SET BSP_DEVICE_DIR NORMALIZE "${bsp_series_dir}/device/${BSP_DEVICE}")

include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/linker.cmake")
bsp_resolve_device_toolchain_files(
    "${BSP_DEVICE_DIR}" "${BSP_DEVICE_STARTUP}" "${BSP_DEVICE_MEMORY_LAYOUT}"
    BSP_STARTUP_FILE BSP_LINKER_SCRIPT)

include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/cube.cmake")

# 芯片链接脚本按 FIRMWARE_COMPILER_FAMILY 选自 device/<芯片>/<编译器族>/，内存布局对齐 gcc/*.ld 原型。
bsp_target_link_script(${CMAKE_PROJECT_NAME} "${BSP_LINKER_SCRIPT}" "${CMAKE_PROJECT_NAME}.map")

# 框架源码自动纳入编译，具体外设由 hal_peripheral.hpp 的宏决定是否生效。
# 仅收集当前平台的公用实现及所选系列，避免其他 SDK 和系列混入。
file(GLOB_RECURSE bsp_sources CONFIGURE_DEPENDS
    RELATIVE "${CMAKE_CURRENT_SOURCE_DIR}"
    "${CMAKE_CURRENT_SOURCE_DIR}/common/*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/common/*.cpp"
    "${bsp_series_dir}/*.c"
    "${bsp_series_dir}/*.cpp")

# device 内可存放多个型号和工具链启动文件，只采用上面按工具链选中的启动文件。
list(FILTER bsp_sources EXCLUDE REGEX "^series/[^/]+/device/")

target_sources(${CMAKE_PROJECT_NAME} PRIVATE ${bsp_sources})
target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE "${bsp_series_dir}" "${BSP_DEVICE_DIR}")
target_compile_definitions(${CMAKE_PROJECT_NAME} PRIVATE
    BSP_CPU_NVIC_PRIORITY_BITS=${BSP_CPU_NVIC_PRIORITY_BITS})
target_link_libraries(${CMAKE_PROJECT_NAME} stm32cubemx)
