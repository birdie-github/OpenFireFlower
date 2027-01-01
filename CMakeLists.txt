cmake_minimum_required(VERSION 3.15)
project(OpenFireFlower LANGUAGES CXX)

add_library(fireflower_core STATIC src/core/shell.cpp)
target_compile_features(fireflower_core PUBLIC cxx_std_17)
target_include_directories(fireflower_core PUBLIC src)

include(CTest)
if(BUILD_TESTING)
    add_executable(shell_test tests/shell.cpp)
    target_link_libraries(shell_test PRIVATE fireflower_core)
    add_test(NAME shell_flight COMMAND shell_test)
endif()
