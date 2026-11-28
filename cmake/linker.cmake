# 跨工具链芯片启动文件、链接脚本后缀映射与链接器参数下发。
# board.cmake 只提供无后缀的词干（BSP_DEVICE_STARTUP / BSP_DEVICE_MEMORY_LAYOUT），
# 具体文件位于 device/<芯片>/<FIRMWARE_COMPILER_FAMILY>/，内存布局以 gcc/*.ld 为唯一原型基准。

function(bsp_resolve_device_toolchain_files device_dir startup_stem layout_stem out_startup out_linker)
    if(FIRMWARE_COMPILER_FAMILY STREQUAL "gcc")
        set(script_ext ld)
    elseif(FIRMWARE_COMPILER_FAMILY STREQUAL "armclang")
        set(script_ext sct)
    elseif(FIRMWARE_COMPILER_FAMILY STREQUAL "iar")
        set(script_ext icf)
    else()
        message(FATAL_ERROR
            "Unsupported compiler family '${FIRMWARE_COMPILER_FAMILY}' (toolchain='${FIRMWARE_TOOLCHAIN}')")
    endif()

    cmake_path(SET resolved_startup NORMALIZE "${device_dir}/${FIRMWARE_COMPILER_FAMILY}/${startup_stem}.s")
    if(NOT EXISTS "${resolved_startup}")
        message(FATAL_ERROR
            "Device startup file is missing for '${FIRMWARE_COMPILER_FAMILY}': ${resolved_startup}")
    endif()

    # 链接脚本按 板卡目录 -> 业务 App/linker -> 芯片默认目录 顺序解析，允许业务项目定制分区布局。
    set(linker_candidates)
    if(DEFINED BSP_ACTIVE_BOARD_DIR)
        list(APPEND linker_candidates "${BSP_ACTIVE_BOARD_DIR}/${FIRMWARE_COMPILER_FAMILY}/${layout_stem}.${script_ext}")
    endif()
    list(APPEND linker_candidates
        "${CMAKE_SOURCE_DIR}/App/linker/${FIRMWARE_COMPILER_FAMILY}/${layout_stem}.${script_ext}"
        "${device_dir}/${FIRMWARE_COMPILER_FAMILY}/${layout_stem}.${script_ext}")

    set(resolved_linker "")
    foreach(candidate IN LISTS linker_candidates)
        cmake_path(SET normalized_candidate NORMALIZE "${candidate}")
        if(EXISTS "${normalized_candidate}")
            set(resolved_linker "${normalized_candidate}")
            break()
        endif()
    endforeach()
    if(NOT resolved_linker)
        message(FATAL_ERROR
            "Device linker script '${layout_stem}.${script_ext}' is missing for '${FIRMWARE_COMPILER_FAMILY}'; "
            "searched: ${linker_candidates}")
    endif()

    set(${out_startup} "${resolved_startup}" PARENT_SCOPE)
    set(${out_linker} "${resolved_linker}" PARENT_SCOPE)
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
