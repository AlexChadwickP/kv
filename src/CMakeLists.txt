add_library(kv_core
    kv/store.cpp
        kv/resp.cpp
        kv/resp.hpp)
target_include_directories(kv_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_options(kv_core PRIVATE -fno-exceptions)
kv_set_warnings(kv_core)

add_executable(kv_server main.cpp)
target_link_libraries(kv_server PRIVATE kv_core)
target_compile_options(kv_server PRIVATE -fno-exceptions)
kv_set_warnings(kv_server)
