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
    # Removed -march=native to allow cross-compilation and generic builds
    set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} -O3")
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

# Additional minimal build options for size reduction
set(USE_XNNPACK OFF CACHE BOOL "Use XNNPACK" FORCE)
set(USE_QNNPACK OFF CACHE BOOL "Use QNNPACK" FORCE)
set(USE_PYTORCH_QNNPACK OFF CACHE BOOL "Use PyTorch QNNPACK" FORCE)
set(USE_NUMPY OFF CACHE BOOL "Use NumPy" FORCE)
set(USE_TBB OFF CACHE BOOL "Use TBB" FORCE)
set(USE_SLEEF OFF CACHE BOOL "Use SLEEF" FORCE)
set(ATEN_NO_TEST ON CACHE BOOL "Disable ATen tests" FORCE)

# Define CAFFE2_PERF_WITH_AVX2 as a compile definition before including PyTorch
# This is required when AVX2 is enabled by the compiler (e.g. -march=native or default)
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

# Set output directory and link flags
set_target_properties(libtorch-starter PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
    LINK_FLAGS "-static-libgcc -static-libstdc++ -Wl,--gc-sections -Wl,--strip-all"
)

# Try to find and link static versions of libraries
find_library(NUMA_STATIC_LIB libnuma.a)
if(NUMA_STATIC_LIB)
    message(STATUS "Found static libnuma: ${NUMA_STATIC_LIB}")
    # Link static libnuma directly
    target_link_libraries(libtorch-starter PRIVATE ${NUMA_STATIC_LIB})
endif()

# Override PyTorch's dynamic linking with static versions
# This removes the dynamic gcc_s and uses static version
target_link_options(libtorch-starter PRIVATE 
    "LINKER:--push-state,--as-needed"
    "LINKER:--static"
    "LINKER:-lgcc"
    "LINKER:-lgcc_eh"  
    "LINKER:--pop-state"
)
