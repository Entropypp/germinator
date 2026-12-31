set(WALLYCORE_ENABLE_TESTS OFF CACHE BOOL "" FORCE)
set(WALLYCORE_INSTALL OFF CACHE BOOL "" FORCE)
set(WALLYCORE_BUILD_ELEMENTS OFF CACHE BOOL "" FORCE)
set(WALLYCORE_MINIMAL ON CACHE BOOL "" FORCE)

add_subdirectory(
    ${CMAKE_CURRENT_LIST_DIR}/../../external/libwally-core
    ${CMAKE_BINARY_DIR}/libwally-core
)

add_library(usermod_germinator_crypto INTERFACE)
target_sources(usermod_germinator_crypto INTERFACE
    ${CMAKE_CURRENT_LIST_DIR}/mod_germinator_crypto.c
)
target_include_directories(usermod_germinator_crypto INTERFACE
    ${CMAKE_CURRENT_LIST_DIR}
    ${CMAKE_CURRENT_LIST_DIR}/../../external/libwally-core/include
)
target_link_libraries(usermod_germinator_crypto INTERFACE wallycore)
target_link_libraries(usermod INTERFACE usermod_germinator_crypto)
