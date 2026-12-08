# 跨平台启动文件、链接脚本与可选 memory.hpp 成套解析与下发。
# FRAMEWORK（默认）：<device_dir>/<FIRMWARE_COMPILER_FAMILY>/ 与 <device_dir>/memory.hpp
# BOARD：<BSP_BOARD_DIR>/<FIRMWARE_COMPILER_FAMILY>/（回退平台生成文件）与可选 <BSP_BOARD_DIR>/memory.hpp

set(BSP_STARTUP_LINKER_SOURCE FRAMEWORK CACHE STRING "Selected startup file and linker script source")
set_property(CACHE BSP_STARTUP_LINKER_SOURCE PROPERTY STRINGS FRAMEWORK BOARD)
if(NOT BSP_STARTUP_LINKER_SOURCE MATCHES "^(FRAMEWORK|BOARD)$")
    message(FATAL_ERROR "BSP_STARTUP_LINKER_SOURCE must be FRAMEWORK or BOARD (got '${BSP_STARTUP_LINKER_SOURCE}')")
endif()

function(_bsp_first_existing out_file)
    foreach(candidate IN LISTS ARGN)
        if(candidate AND EXISTS "${candidate}" AND NOT IS_DIRECTORY "${candidate}")
            cmake_path(SET hit NORMALIZE "${candidate}")
            set(${out_file} "${hit}" PARENT_SCOPE)
            return()
        endif()
    endforeach()
endfunction()

function(bsp_target_link_script target linker_script map_file)
    if(CMAKE_C_COMPILER_ID STREQUAL "GNU")
        target_link_options(${target} PRIVATE "-T${linker_script}" "-Wl,-Map=${map_file}")
    elseif(CMAKE_C_COMPILER_ID STREQUAL "ARMClang")
        target_link_options(${target} PRIVATE
            "LINKER:--scatter=${linker_script}"
            "LINKER:--keep=*(.nomados_init.*)"
            "LINKER:--map"
            "LINKER:--list=${map_file}")
    elseif(CMAKE_C_COMPILER_ID STREQUAL "IAR")
        target_link_options(${target} PRIVATE
            "LINKER:--config" "LINKER:${linker_script}"
            "LINKER:--keep" "LINKER:__nomados_init_*"
            "LINKER:--map" "LINKER:${map_file}")
    else()
        message(FATAL_ERROR "Linker script flags are not implemented for compiler '${CMAKE_C_COMPILER_ID}'")
    endif()
    set_property(TARGET ${target} APPEND PROPERTY LINK_DEPENDS "${linker_script}")
endfunction()

function(bsp_configure_target_layout target device_dir startup_stem layout_stem)
    if(FIRMWARE_COMPILER_FAMILY STREQUAL "gcc")
        set(ext ld)
    elseif(FIRMWARE_COMPILER_FAMILY STREQUAL "armclang")
        set(ext sct)
    elseif(FIRMWARE_COMPILER_FAMILY STREQUAL "iar")
        set(ext icf)
    else()
        message(FATAL_ERROR "Unsupported compiler family '${FIRMWARE_COMPILER_FAMILY}'")
    endif()

    if(BSP_STARTUP_LINKER_SOURCE STREQUAL "FRAMEWORK")
        set(memory_dir "${device_dir}")
        set(dir "${device_dir}/${FIRMWARE_COMPILER_FAMILY}")
        set(startup_candidates "${dir}/${startup_stem}.s" "${dir}/${startup_stem}.S")
        set(linker_candidates  "${dir}/${layout_stem}.${ext}")
    else()
        set(memory_dir "${BSP_BOARD_DIR}")
        set(dir "${BSP_BOARD_DIR}/${FIRMWARE_COMPILER_FAMILY}")
        file(GLOB _bsp_watch CONFIGURE_DEPENDS "${BSP_BOARD_DIR}/*" "${dir}/*")
        set(gen_ld_in_board "")
        if(BSP_GENERATED_LINKER_SCRIPT)
            cmake_path(GET BSP_GENERATED_LINKER_SCRIPT FILENAME gen_ld_name)
            set(gen_ld_in_board "${dir}/${gen_ld_name}")
        endif()
        set(startup_candidates "${dir}/${startup_stem}.s" "${dir}/${startup_stem}.S" "${BSP_GENERATED_STARTUP_FILE}")
        set(linker_candidates  "${dir}/${layout_stem}.${ext}" "${gen_ld_in_board}" "${BSP_GENERATED_LINKER_SCRIPT}")
    endif()

    _bsp_first_existing(startup_file ${startup_candidates})
    _bsp_first_existing(linker_script ${linker_candidates})
    if(NOT startup_file OR NOT linker_script)
        message(FATAL_ERROR "Missing startup/linker for '${FIRMWARE_COMPILER_FAMILY}' "
            "(BSP_STARTUP_LINKER_SOURCE=${BSP_STARTUP_LINKER_SOURCE}); searched: ${startup_candidates} | ${linker_candidates}")
    endif()

    if(BSP_STARTUP_LINKER_SOURCE STREQUAL "BOARD" AND FIRMWARE_COMPILER_FAMILY STREQUAL "gcc")
        set_property(SOURCE "${startup_file}" TARGET_DIRECTORY ${target}
            APPEND PROPERTY COMPILE_DEFINITIONS "__libc_init_array=BSP_SkipEarlyCxxInit")
    endif()

    target_sources(${target} PRIVATE "${startup_file}")
    bsp_target_link_script(${target} "${linker_script}" "${target}.map")
    if(EXISTS "${memory_dir}/memory.hpp")
        target_include_directories(${target} PRIVATE "${memory_dir}")
        target_compile_definitions(${target} PRIVATE BSP_HAS_MEMORY_HPP)
    endif()

    cmake_path(RELATIVE_PATH startup_file BASE_DIRECTORY "${CMAKE_SOURCE_DIR}" OUTPUT_VARIABLE startup_rel)
    cmake_path(RELATIVE_PATH linker_script BASE_DIRECTORY "${CMAKE_SOURCE_DIR}" OUTPUT_VARIABLE linker_rel)
    message(STATUS "[BSP] layout=${BSP_STARTUP_LINKER_SOURCE} | startup=${startup_rel} | linker=${linker_rel}")
endfunction()
