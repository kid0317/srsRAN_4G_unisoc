cmake_minimum_required(VERSION 3.14)
project(cell_gain_demo CXX)

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 覆盖率选项（演示二D REFACTOR 后开启，生成 gcov 数据供准出报告使用）
option(ENABLE_COVERAGE "Enable gcov coverage instrumentation" OFF)
if(ENABLE_COVERAGE)
    add_compile_options(-fprofile-arcs -ftest-coverage)
    add_link_options(--coverage)
endif()

# 查找 gtest / gmock（Ubuntu: apt install libgtest-dev libgmock-dev）
find_library(GTEST_LIB gtest REQUIRED HINTS /usr/lib/x86_64-linux-gnu)
find_library(GTEST_MAIN_LIB gtest_main REQUIRED HINTS /usr/lib/x86_64-linux-gnu)
find_library(GMOCK_LIB gmock REQUIRED HINTS /usr/lib/x86_64-linux-gnu)

# 被测实现
add_library(cell_gain_impl OBJECT cell_gain.cc)
target_include_directories(cell_gain_impl PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

# 测试可执行文件
add_executable(test_cell_gain
    test_cell_gain.cc
    $<TARGET_OBJECTS:cell_gain_impl>
)
target_include_directories(test_cell_gain PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(test_cell_gain
    ${GTEST_LIB}
    ${GTEST_MAIN_LIB}
    ${GMOCK_LIB}
    pthread
)

enable_testing()
add_test(NAME cell_gain_tests COMMAND test_cell_gain)
