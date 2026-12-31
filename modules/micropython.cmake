# libwally uses C malloc(). The RP2 port reserves no C heap by default, which
# makes the Pico SDK panic ("Out of memory") on the first allocation.
if(NOT MICROPY_C_HEAP_SIZE OR MICROPY_C_HEAP_SIZE LESS 16384)
    set(MICROPY_C_HEAP_SIZE 16384)
endif()

include(${CMAKE_CURRENT_LIST_DIR}/libwally/micropython.cmake)
