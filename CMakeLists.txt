cmake_minimum_required(VERSION 3.15)
project(Simple-ECS LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include_directories(include)

add_executable(simple_ecs_benchmark src/main.cpp)

if(MSVC)
    target_compile_options(simple_ecs_benchmark PRIVATE /W4 /O2)
else()
    target_compile_options(simple_ecs_benchmark PRIVATE -Wall -Wextra -O3 -march=native)
endif()
