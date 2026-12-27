cmake_minimum_required(VERSION 3.10)
project(hmcoop CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(version SHARED
    src/version_proxy.cpp
    src/version_stubs.cpp
    src/ue/reflection.cpp
    src/ue/hooks.cpp
    src/net/udp_socket.cpp
    src/coop/session.cpp
    src/coop/module_dir.cpp
    src/coop/actors.cpp
    src/coop/world_sync.cpp
)

target_include_directories(version PRIVATE src src/ue src/net src/coop)
target_link_libraries(version ws2_32 kernel32)

set_target_properties(version PROPERTIES
    OUTPUT_NAME version
    PREFIX ""
    SUFFIX .dll
)
