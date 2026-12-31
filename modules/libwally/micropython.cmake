set(WALLYCORE_ENABLE_TESTS OFF CACHE BOOL "" FORCE)
set(WALLYCORE_INSTALL OFF CACHE BOOL "" FORCE)
set(WALLYCORE_BUILD_ELEMENTS OFF CACHE BOOL "" FORCE)
set(WALLYCORE_MINIMAL ON CACHE BOOL "" FORCE)

add_subdirectory(
    ${CMAKE_CURRENT_LIST_DIR}/../../external/libwally-core
    ${CMAKE_BINARY_DIR}/libwally-core
)
target_compile_definitions(wallycore PRIVATE SEEDMATE_PBKDF2_DEBUG)

add_library(usermod_seedmate_crypto INTERFACE)
target_sources(usermod_seedmate_crypto INTERFACE
    ${CMAKE_CURRENT_LIST_DIR}/mod_seedmate_crypto.c
)
target_include_directories(usermod_seedmate_crypto INTERFACE
    ${CMAKE_CURRENT_LIST_DIR}
    ${CMAKE_CURRENT_LIST_DIR}/../../external/libwally-core/include
)
target_link_libraries(usermod_seedmate_crypto INTERFACE wallycore)
target_link_libraries(usermod INTERFACE usermod_seedmate_crypto)
