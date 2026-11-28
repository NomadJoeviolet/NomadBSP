# 板型只选择平台；SDK 接入、源码和系列目录由对应平台维护。
if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/platform/${BSP_PLATFORM}/CMakeLists.txt")
    message(FATAL_ERROR "BSP platform is not supported: ${BSP_PLATFORM}")
endif()
set(bsp_board_display "${BSP_BOARD}")
if(DEFINED BSP_BOARD_DIR)
    cmake_path(RELATIVE_PATH BSP_BOARD_DIR BASE_DIRECTORY "${CMAKE_SOURCE_DIR}" OUTPUT_VARIABLE bsp_board_display)
endif()
message(STATUS "[BSP] board=${bsp_board_display} | ${BSP_PLATFORM}/${BSP_SERIES}/${BSP_MCU} | "
    "toolchain=${FIRMWARE_TOOLCHAIN} | ${CMAKE_BUILD_TYPE} -${FIRMWARE_OPTIMIZATION} -g${FIRMWARE_DEBUG_LEVEL}")
target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/platform/${BSP_PLATFORM}")
add_subdirectory("platform/${BSP_PLATFORM}")
