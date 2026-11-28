# 根据根作用域的 FIRMWARE_TOOLCHAIN 解析具体工具链文件（如 gcc-arm-none-eabi.cmake），
# 并导出编译器族名 FIRMWARE_COMPILER_FAMILY（gcc / armclang / iar）供启动、链接与内核端口目录索引。
# 必须在 project() 之前包含；禁止在同一构建目录内直接切换工具链。
if(NOT FIRMWARE_TOOLCHAIN)
    message(FATAL_ERROR "FIRMWARE_TOOLCHAIN must not be empty")
endif()

if(DEFINED FIRMWARE_ACTIVE_TOOLCHAIN
        AND NOT FIRMWARE_ACTIVE_TOOLCHAIN STREQUAL FIRMWARE_TOOLCHAIN)
    message(FATAL_ERROR
        "FIRMWARE_TOOLCHAIN changed from '${FIRMWARE_ACTIVE_TOOLCHAIN}' to '${FIRMWARE_TOOLCHAIN}'; "
        "clean the build directory before switching toolchains")
endif()
set(FIRMWARE_ACTIVE_TOOLCHAIN "${FIRMWARE_TOOLCHAIN}"
    CACHE INTERNAL "Toolchain locked for this build directory" FORCE)

if(FIRMWARE_TOOLCHAIN MATCHES "^gcc(-|$)")
    set(FIRMWARE_COMPILER_FAMILY gcc)
elseif(FIRMWARE_TOOLCHAIN MATCHES "^(armclang|starm-clang)(-|$)")
    set(FIRMWARE_COMPILER_FAMILY armclang)
elseif(FIRMWARE_TOOLCHAIN MATCHES "^iar(-|$)")
    set(FIRMWARE_COMPILER_FAMILY iar)
else()
    message(FATAL_ERROR "Unrecognized FIRMWARE_TOOLCHAIN '${FIRMWARE_TOOLCHAIN}'")
endif()

if(DEFINED BSP_CPU_ARCHITECTURE
        AND FIRMWARE_TOOLCHAIN MATCHES "(^|-)(arm|armclang|starm-clang)"
        AND NOT BSP_CPU_ARCHITECTURE STREQUAL "arm")
    message(FATAL_ERROR
        "Toolchain '${FIRMWARE_TOOLCHAIN}' targets 'arm', which mismatches board architecture '${BSP_CPU_ARCHITECTURE}'")
endif()

if(NOT CMAKE_TOOLCHAIN_FILE)
    set(CMAKE_TOOLCHAIN_FILE "${CMAKE_CURRENT_LIST_DIR}/${FIRMWARE_TOOLCHAIN}.cmake")
endif()
if(NOT EXISTS "${CMAKE_TOOLCHAIN_FILE}")
    message(FATAL_ERROR
        "Toolchain '${FIRMWARE_TOOLCHAIN}' is not implemented (expected ${CMAKE_TOOLCHAIN_FILE})")
endif()
