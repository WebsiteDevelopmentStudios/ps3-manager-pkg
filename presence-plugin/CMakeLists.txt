cmake_minimum_required(VERSION 3.20)
project(ps3_toolkit_presence C)
include(ps3-self)

ps3_prx_stub_library(vshmain_imports EXPORTS vshmain.yml ARCHIVE_NAME vshmain_imports ABI ilp32)
ps3_prx_stub_library(paf_imports EXPORTS paf.yml ARCHIVE_NAME paf_imports ABI ilp32)
ps3_prx_stub_library(sys_net_imports EXPORTS sys_net.yml ARCHIVE_NAME sys_net_imports ABI ilp32)

add_executable(ps3-toolkit-presence module.c)
target_compile_features(ps3-toolkit-presence PRIVATE c_std_11)
target_compile_options(ps3-toolkit-presence PRIVATE -Wall -Wextra -fno-jump-tables)
target_include_directories(ps3-toolkit-presence PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(ps3-toolkit-presence PRIVATE rt lv2 sys_net_imports paf_imports vshmain_imports)
ps3_add_prx(ps3-toolkit-presence OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/ps3_toolkit_presence.prx" SIGN)
