cmake_minimum_required(VERSION 3.15)
project(GPUVerification C)

# Set C standard
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

# Add subdirectories
add_subdirectory(hle)
add_subdirectory(verification)
