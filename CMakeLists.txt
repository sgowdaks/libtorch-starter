cmake_minimum_required(VERSION 3.18 FATAL_ERROR)
project(libtorch-starter)

# Set C++ standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Use large memory model to avoid relocation overflows in large static binaries
# The -mcmodel=large is needed for static linking all CUDA libraries which creates a huge binary
add_compile_options(-mcmodel=large)
add_link_options(-mcmodel=large)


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

# PyTorch build options - Minimal CPU-only build (override with -DUSE_CUDA=ON for CUDA builds)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "Build shared libraries" FORCE)

# Disable PyTorch's automatic NUMA detection to prevent dynamic linking
set(USE_NUMA OFF CACHE BOOL "Disable PyTorch NUMA detection" FORCE)

# CUDA support (can be enabled via -DUSE_CUDA=ON)
option(USE_CUDA "Use CUDA" OFF)
if(USE_CUDA)
    message(STATUS "CUDA support enabled with static linking")
    set(USE_CUDNN ON CACHE BOOL "Use CUDNN" FORCE)
    # Restrict to Volta (7.0) and Ampere (8.0, 8.6) architectures to reduce build time and size
    set(TORCH_CUDA_ARCH_LIST "7.0;8.0;8.6" CACHE STRING "CUDA architectures" FORCE)
    # Disable flash attention and memory efficient attention to avoid build complexity
    set(USE_FLASH_ATTENTION OFF CACHE BOOL "Use Flash Attention" FORCE)
    set(USE_MEM_EFF_ATTENTION OFF CACHE BOOL "Use Memory Efficient Attention" FORCE)
    
    # Enable static linking of CUDA libraries
    set(CUDA_USE_STATIC_CUDA_RUNTIME ON CACHE BOOL "Use static CUDA runtime" FORCE)
    set(CAFFE2_STATIC_LINK_CUDA ON CACHE BOOL "Statically link CUDA" FORCE)
    set(CAFFE2_USE_CUDNN ON CACHE BOOL "Use cuDNN" FORCE)
    set(USE_STATIC_CUDNN ON CACHE BOOL "Use static cuDNN" FORCE)
else()
    set(USE_CUDA OFF CACHE BOOL "Use CUDA" FORCE)
    set(USE_CUDNN OFF CACHE BOOL "Use CUDNN" FORCE)
endif()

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


# Initialize list for external static libraries
set(EXT_STATIC_LIBS "")

# For CUDA builds, find static libraries BEFORE adding PyTorch subdirectory
# This allows us to pass these variables to the PyTorch build system
if(USE_CUDA)
    # Find CUDA toolkit to get library paths
    find_package(CUDAToolkit REQUIRED)
    
    # Define CUDA libraries to find (automatically adds _static suffix except for special cases)
    set(CUDA_STATIC_LIBS
        "cudart"
        "culibos"
        "cudnn_ops"
        "cudnn_cnn"
        "cudnn_engines_runtime_compiled"
        "cudnn_engines_precompiled"
        "cublas"
        "cublasLt"
        "cusparse"
        "cufft"
        "curand"
        "cusolver"
        "cusolver_lapack"
        "cusolver_metis"
        "nvJitLink"
    )
    
    # Start linker group to resolve circular dependencies between static libraries
    list(APPEND EXT_STATIC_LIBS "-Wl,--start-group")
    
    # Find all libraries (force static by specifying .a extension)
    foreach(LIBNAME ${CUDA_STATIC_LIBS})
        # Most libraries have _static suffix, except culibos which is already static
        if(LIBNAME STREQUAL "culibos")
            set(LIBNAME_FULL "${LIBNAME}")
        else()
            set(LIBNAME_FULL "${LIBNAME}_static")
        endif()
        
        # Set search hints - cuDNN may be in /usr/lib/x86_64-linux-gnu
        set(LIB_HINTS ${CUDAToolkit_LIBRARY_DIR})
        if(LIBNAME_FULL MATCHES "^cudnn")
            list(APPEND LIB_HINTS /usr/lib/x86_64-linux-gnu)
        endif()

        # Search for the .a file explicitly to ensure we get static version
        find_library(${LIBNAME_FULL} NAMES lib${LIBNAME_FULL}.a HINTS ${LIB_HINTS})
        
        # Add library if found
        if(${LIBNAME_FULL})
            list(APPEND EXT_STATIC_LIBS ${${LIBNAME_FULL}})
            message(STATUS "Static link: ${LIBNAME_FULL}")
        endif()
    endforeach()
    
    # End linker group
    list(APPEND EXT_STATIC_LIBS "-Wl,--end-group")

    
    # Find zlib and nvrtc (needed by cuDNN graph) and add to CUDA static libs
    find_library(ZLIB_STATIC_LIB libz.a)
    if(ZLIB_STATIC_LIB)
        message(STATUS "Found static zlib: ${ZLIB_STATIC_LIB}")
        list(APPEND EXT_STATIC_LIBS ${ZLIB_STATIC_LIB})
    endif()
    
    find_library(NVRTC_LIB libnvrtc.so PATHS ${CUDA_TOOLKIT_ROOT_DIR}/lib64 /usr/local/cuda/lib64)
    if(NVRTC_LIB)
        message(STATUS "Found nvrtc: ${NVRTC_LIB}")
        list(APPEND EXT_STATIC_LIBS ${NVRTC_LIB})
    endif()
    
    # Enable static linking of CUDA libraries
    set(CUDA_USE_STATIC_CUDA_RUNTIME ON CACHE BOOL "Use static CUDA runtime" FORCE)
    set(CAFFE2_STATIC_LINK_CUDA ON CACHE BOOL "Statically link CUDA" FORCE)
    set(CAFFE2_USE_CUDNN ON CACHE BOOL "Use cuDNN" FORCE)
    set(USE_STATIC_CUDNN ON CACHE BOOL "Use static cuDNN" FORCE)
endif()

# Add PyTorch source directory
add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/libs/pytorch)

# Workaround for PyTorch build system race condition with CUDA builds:
# PyTorch generates headers in build/torch/headeronly/ but the include path expects them
# at build/libs/pytorch/torch/headeronly/. Create a symlink to bridge the gap.
# This must happen after PyTorch's subdirectory is added but before compilation starts.
if(USE_CUDA)
    set(TORCH_HEADERONLY_SRC "${CMAKE_BINARY_DIR}/torch/headeronly")
    set(TORCH_HEADERONLY_LINK "${CMAKE_BINARY_DIR}/libs/pytorch/torch/headeronly")
    
    # Remove any existing directory/link to avoid conflicts
    file(REMOVE_RECURSE "${TORCH_HEADERONLY_LINK}")
    
    # Create the parent directory if it doesn't exist
    file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/libs/pytorch/torch")
    
    # Create symlink pointing to the actual generated headers location
    # Note: CMAKE_CREATE_SYMLINK doesn't work reliably across platforms for directories,
    # so we use execute_process with ln on Unix-like systems
    if(UNIX)
        execute_process(
            COMMAND ${CMAKE_COMMAND} -E create_symlink
                "${CMAKE_BINARY_DIR}/torch/headeronly"
                "${TORCH_HEADERONLY_LINK}"
            RESULT_VARIABLE SYMLINK_RESULT
        )
        if(NOT SYMLINK_RESULT EQUAL 0)
            message(WARNING "Failed to create symlink for PyTorch headers. Build may fail.")
        else()
            message(STATUS "Created symlink: ${TORCH_HEADERONLY_LINK} -> ${TORCH_HEADERONLY_SRC}")
        endif()
    endif()
    
    # Create a custom target to ensure header generation happens before any compilation
    # This prevents race conditions where files try to include headers before they're generated
    add_custom_target(ensure_torch_headers ALL
        DEPENDS generate-torch-sources headers headeronly
        COMMENT "Ensuring PyTorch headers are generated before compilation"
    )
endif()




# Add executable
add_executable(libtorch-starter src/main.cpp)

# For CUDA builds, ensure headers are generated before compiling our executable
if(USE_CUDA)
    add_dependencies(libtorch-starter ensure_torch_headers)
endif()

# Include directories from PyTorch build
target_include_directories(libtorch-starter PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/libs/pytorch
    ${CMAKE_CURRENT_SOURCE_DIR}/libs/pytorch/torch/csrc/api/include
    ${CMAKE_BINARY_DIR}/aten/src
    ${CMAKE_CURRENT_SOURCE_DIR}/libs/pytorch/aten/src
    ${CMAKE_BINARY_DIR}
    ${CMAKE_BINARY_DIR}/caffe2/aten/src
    ${CMAKE_BINARY_DIR}/torch  # For generated headers like cmake_macros.h
)

# Find and link static libnuma BEFORE linking torch to ensure proper link order
find_library(NUMA_STATIC_LIB NAMES libnuma.a PATHS /usr/lib/x86_64-linux-gnu /usr/lib64 /usr/lib)
if(NUMA_STATIC_LIB)
    message(STATUS "Found static libnuma: ${NUMA_STATIC_LIB}")
else()
    message(FATAL_ERROR "Static libnuma not found. Install with: sudo apt install libnuma-dev")
endif()

# Link against LibTorch (static)
target_link_libraries(libtorch-starter PRIVATE torch)

# Link static CUDA libraries found earlier
if(EXT_STATIC_LIBS)
    list(APPEND EXT_STATIC_LIBS dl)  # dynamic linking loader
    target_link_libraries(libtorch-starter PRIVATE ${EXT_STATIC_LIBS})
endif()

# Link static libnuma AFTER torch to override PyTorch's dynamic version
target_link_libraries(libtorch-starter PRIVATE ${NUMA_STATIC_LIB})

# Set output directory and link flags
set_target_properties(libtorch-starter PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
    LINK_FLAGS "-Wl,--gc-sections -Wl,--strip-all -no-pie -Wl,--no-relax"
)

# Override PyTorch's dynamic linking with static versions
# This removes the dynamic gcc_s and uses static version
target_link_options(libtorch-starter PRIVATE 
    "-static-libgcc"
    "-static-libstdc++"
    "LINKER:--push-state,--as-needed"
    "LINKER:--static"
    "LINKER:-lgcc"
    "LINKER:-lgcc_eh"  
    "LINKER:--pop-state"
)
