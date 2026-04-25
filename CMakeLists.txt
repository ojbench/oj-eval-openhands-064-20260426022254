cmake_minimum_required(VERSION 3.15)
project(modern_cpp_printf CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Add compiler flags
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -O2")

# Create executable named 'code'
add_executable(code main.cpp)

# Include current directory for printf.h
target_include_directories(code PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
