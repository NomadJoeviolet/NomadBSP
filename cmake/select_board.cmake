# 按优先级解析目标板卡（显式 BSP_BOARD_DIR > App/board/<board> > BSP/board/<board>），
# 并在构建目录内锁定已生效的板卡路径，防止直接切板导致缓存的工具链参数与生成子目录错配。
if(NOT BSP_BOARD AND NOT DEFINED BSP_BOARD_DIR)
    message(FATAL_ERROR "BSP_BOARD must not be empty")
endif()

if(NOT DEFINED BSP_BOARD_DIR)
    foreach(bsp_board_candidate IN ITEMS
            "${CMAKE_SOURCE_DIR}/App/board/${BSP_BOARD}"
            "${CMAKE_CURRENT_LIST_DIR}/../board/${BSP_BOARD}")
        if(EXISTS "${bsp_board_candidate}/board.cmake")
            set(BSP_BOARD_DIR "${bsp_board_candidate}")
            break()
        endif()
    endforeach()
endif()

if(NOT DEFINED BSP_BOARD_DIR OR NOT EXISTS "${BSP_BOARD_DIR}/board.cmake")
    message(FATAL_ERROR "BSP board '${BSP_BOARD}' not found in App/board/ or BSP/board/")
endif()
cmake_path(SET BSP_BOARD_DIR NORMALIZE "${BSP_BOARD_DIR}")

if(DEFINED BSP_ACTIVE_BOARD_DIR AND NOT BSP_ACTIVE_BOARD_DIR STREQUAL BSP_BOARD_DIR)
    message(FATAL_ERROR
        "Resolved board directory changed from '${BSP_ACTIVE_BOARD_DIR}' to '${BSP_BOARD_DIR}'; "
        "clean the build directory before switching boards")
endif()
set(BSP_ACTIVE_BOARD_DIR "${BSP_BOARD_DIR}"
    CACHE INTERNAL "Board directory locked for this build directory" FORCE)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${BSP_BOARD_DIR}/board.cmake")

include("${BSP_BOARD_DIR}/board.cmake")
