# This file was automatically generated for projects
# without default 'CMakeLists.txt' file.

set(EDGE_IMPULSE_DIR "${CMAKE_CURRENT_LIST_DIR}/../../edge-impulse-sdk")
if(NOT EXISTS "${EDGE_IMPULSE_DIR}")
    message(FATAL_ERROR "edge-impulse-sdk not found at ${EDGE_IMPULSE_DIR}")
endif()

FILE(GLOB_RECURSE app_sources ${CMAKE_SOURCE_DIR}/src/*.*)

FILE(GLOB_RECURSE ei_sources
    "${EDGE_IMPULSE_DIR}/*.c"
    "${EDGE_IMPULSE_DIR}/*.cc"
    "${EDGE_IMPULSE_DIR}/*.cpp"
    "${EDGE_IMPULSE_DIR}/*.s"
    "${EDGE_IMPULSE_DIR}/*.S"
)
list(FILTER ei_sources EXCLUDE REGEX "/CMSIS/")
list(LENGTH ei_sources ei_count)
message(STATUS "Edge-Impulse: ${ei_count} source files found")

idf_component_register(
    SRCS
        ${app_sources}
        ${ei_sources}
)