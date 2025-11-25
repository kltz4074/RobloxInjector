cmake_minimum_required(VERSION 3.13)  # Specify the minimum CMake version
project(PidorInjector)                     # Define the project name
set(CMAKE_CXX_STANDARD 14)              # Set the C++ standard to C++14

# Specify the source files
set(SOURCE_FILES src/injector.cpp)

# Create an executable target
add_executable(PidorInjector ${SOURCE_FILES})
