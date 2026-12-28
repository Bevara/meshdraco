cmake_minimum_required(VERSION 3.7)
project(Filters)

include(filters.cmake)

# Hidden symbols: the mesh_*.c files are in several modules of the same page.
add_definitions(-fpic -fvisibility=hidden)

SET(MESHDRACO_SRC
        ${CMAKE_CURRENT_SOURCE_DIR}/dec_draco.c
        ${CMAKE_CURRENT_SOURCE_DIR}/draco_parts.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/draco_stubs.c
)

SET(MESHDRACO_LIBS
        ${CMAKE_CURRENT_SOURCE_DIR}/lib/libdraco.a
)

SET(MESHDRACO_INC
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

set_source_files_properties(${CMAKE_CURRENT_SOURCE_DIR}/draco_parts.cpp
        PROPERTIES COMPILE_FLAGS "-std=c++17 -Os -fno-exceptions -fno-rtti -fvisibility=hidden")

set_source_files_properties(${CMAKE_CURRENT_SOURCE_DIR}/draco_stubs.c PROPERTIES COMPILE_FLAGS "-fno-builtin")

add_filter(meshdraco
        "${MESHDRACO_SRC}"
        "${MESHDRACO_LIBS}"
        []
        ""
        "${MESHDRACO_INC}"
        ""
        "1")
