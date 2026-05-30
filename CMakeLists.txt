cmake_minimum_required(VERSION 3.20)
project(VolLib VERSION 1.0.0 LANGUAGES CXX)

# Enforce modern C++
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
list(APPEND CMAKE_PREFIX_PATH "/opt/homebrew")
# Find your Homebrew packages
find_package(Eigen3 REQUIRED NO_MODULE)
find_package(NLopt REQUIRED)

# Your executable
add_executable(vol_engine main.cpp)

# Link the libraries
target_include_directories(vol_engine PRIVATE include)
target_link_libraries(vol_engine PRIVATE Eigen3::Eigen NLopt::nlopt)
