cmake_minimum_required(VERSION 3.18)

if(NOT DEFINED PICO_SDK_PATH)
    if(DEFINED ENV{PICO_SDK_PATH})
        set(PICO_SDK_PATH "$ENV{PICO_SDK_PATH}")
    else()
        message(FATAL_ERROR "Set PICO_SDK_PATH to a Raspberry Pi Pico SDK checkout")
    endif()
endif()

include(${PICO_SDK_PATH}/external/pico_sdk_import.cmake)

project(seedmate_pico_firmware C CXX ASM)

pico_sdk_init()

set(WALLYCORE_ENABLE_TESTS OFF CACHE BOOL "" FORCE)
set(WALLYCORE_INSTALL OFF CACHE BOOL "" FORCE)
set(WALLYCORE_BUILD_ELEMENTS OFF CACHE BOOL "" FORCE)
set(WALLYCORE_MINIMAL ON CACHE BOOL "" FORCE)

add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/../external/libwally-core
                 ${CMAKE_CURRENT_BINARY_DIR}/libwally-core)

add_executable(seedmate_pico_firmware main.c)
target_link_libraries(seedmate_pico_firmware PRIVATE pico_stdlib wallycore)

pico_enable_stdio_usb(seedmate_pico_firmware 1)
pico_enable_stdio_uart(seedmate_pico_firmware 0)
pico_add_extra_outputs(seedmate_pico_firmware)
