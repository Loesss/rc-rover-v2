cmake_minimum_required(VERSION 3.20)
project(rc_rover_v2_tests LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# assert() must stay enabled
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Debug)
endif()

add_compile_options(-Wall -Wextra)

set(CORE ${CMAKE_SOURCE_DIR}/../firmware/desk_module/core)

add_library(rover_logic STATIC ${CORE}/rover_logic.cpp)
target_include_directories(rover_logic PUBLIC ${CORE})

add_executable(test_rover_logic test_rover_logic.cpp)
target_link_libraries(test_rover_logic PRIVATE rover_logic)

enable_testing()
add_test(NAME rover_logic COMMAND test_rover_logic)
