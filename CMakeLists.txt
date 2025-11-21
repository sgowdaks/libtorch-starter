cmake_minimum_required(VERSION 3.18 FATAL_ERROR)
project(libtorch-starter)

# Set C++ standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Build type
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

# Optimization flags based on build type
if(CMAKE_BUILD_TYPE STREQUAL "Release")
    # Speed optimization: -O3 for maximum performance
    set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} -O3 -march=native -mtune=native")
    # Size reduction: strip symbols and remove unused sections
    set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} -ffunction-sections -fdata-sections")
    # Static linking for C++ runtime and GCC support
    set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -static-libgcc -static-libstdc++")
    set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -Wl,--gc-sections -Wl,--strip-all")
elseif(CMAKE_BUILD_TYPE STREQUAL "MinSizeRel")
    # Minimum size optimization
    set(CMAKE_CXX_FLAGS_MINSIZEREL "${CMAKE_CXX_FLAGS_MINSIZEREL} -Os -ffunction-sections -fdata-sections")
    # Static linking for C++ runtime and GCC support
    set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -static-libgcc -static-libstdc++")
    set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -Wl,--gc-sections -Wl,--strip-all")
endif()

# PyTorch build options - Minimal CPU-only build
set(BUILD_SHARED_LIBS OFF CACHE BOOL "Build shared libraries" FORCE)
set(USE_CUDA OFF CACHE BOOL "Use CUDA" FORCE)
set(USE_CUDNN OFF CACHE BOOL "Use CUDNN" FORCE)
set(USE_ROCM OFF CACHE BOOL "Use ROCm" FORCE)
set(USE_MPS OFF CACHE BOOL "Use MPS" FORCE)
set(USE_DISTRIBUTED OFF CACHE BOOL "Use distributed" FORCE)
set(USE_MKLDNN OFF CACHE BOOL "Use MKLDNN" FORCE)
set(USE_NNPACK OFF CACHE BOOL "Use NNPACK" FORCE)
set(USE_OPENMP OFF CACHE BOOL "Use OpenMP" FORCE)
set(BUILD_PYTHON OFF CACHE BOOL "Build Python bindings" FORCE)
set(BUILD_TEST OFF CACHE BOOL "Build tests" FORCE)
set(BUILD_CAFFE2 OFF CACHE BOOL "Build Caffe2" FORCE)
set(USE_FBGEMM OFF CACHE BOOL "Use FBGEMM" FORCE)
set(USE_KINETO OFF CACHE BOOL "Use Kineto" FORCE)
set(USE_OBSERVERS OFF CACHE BOOL "Use observers" FORCE)
set(BUILD_CUSTOM_PROTOBUF OFF CACHE BOOL "Build custom protobuf" FORCE)

# Define CAFFE2_PERF_WITH_AVX2 as a compile definition before including PyTorch
# This must be set as a compile definition, not just a CMake variable
add_definitions(-DCAFFE2_PERF_WITH_AVX2)

# Add PyTorch source directory
add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/libs/pytorch)

# Add executable
add_executable(libtorch-starter src/main.cpp)

# Include directories from PyTorch build
target_include_directories(libtorch-starter PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/libs/pytorch
    ${CMAKE_CURRENT_SOURCE_DIR}/libs/pytorch/torch/csrc/api/include
    ${CMAKE_BINARY_DIR}/aten/src
    ${CMAKE_CURRENT_SOURCE_DIR}/libs/pytorch/aten/src
    ${CMAKE_BINARY_DIR}
    ${CMAKE_BINARY_DIR}/caffe2/aten/src
)

# Link against LibTorch (static)
target_link_libraries(libtorch-starter PRIVATE torch)

# Set output directory
set_target_properties(libtorch-starter PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)
