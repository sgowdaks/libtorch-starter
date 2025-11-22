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

# For CUDA builds, find static libraries BEFORE adding PyTorch subdirectory
# This allows us to pass these variables to the PyTorch build system
if(USE_CUDA)
    # Find CUDA toolkit to get library paths
    find_package(CUDAToolkit REQUIRED)
    
    # Initialize list for external static libraries
    set(EXT_STATIC_LIBS "")
    
    # CUDA runtime and core libraries
    find_library(CUDART_STATIC libcudart_static.a HINTS ${CUDAToolkit_LIBRARY_DIR})
    find_library(CULIBOS_STATIC libculibos.a HINTS ${CUDAToolkit_LIBRARY_DIR})
    
    # cuDNN v9+ static libraries (multiple components required)
    # Skip cuDNN advanced, graph, heuristic - they have complex interdependencies
    # find_library(CUDNN_ADV_STATIC libcudnn_adv_static.a HINTS ${CUDAToolkit_LIBRARY_DIR} /usr/lib/x86_64-linux-gnu)
    find_library(CUDNN_CNN_STATIC libcudnn_cnn_static.a HINTS ${CUDAToolkit_LIBRARY_DIR} /usr/lib/x86_64-linux-gnu)
    find_library(CUDNN_OPS_STATIC libcudnn_ops_static.a HINTS ${CUDAToolkit_LIBRARY_DIR} /usr/lib/x86_64-linux-gnu)
    find_library(CUDNN_ENGINES_PRECOMPILED_STATIC libcudnn_engines_precompiled_static.a HINTS ${CUDAToolkit_LIBRARY_DIR} /usr/lib/x86_64-linux-gnu)
    find_library(CUDNN_ENGINES_RUNTIME_STATIC libcudnn_engines_runtime_compiled_static.a HINTS ${CUDAToolkit_LIBRARY_DIR} /usr/lib/x86_64-linux-gnu)
    # find_library(CUDNN_GRAPH_STATIC libcudnn_graph_static.a HINTS ${CUDAToolkit_LIBRARY_DIR} /usr/lib/x86_64-linux-gnu)
    # find_library(CUDNN_HEURISTIC_STATIC libcudnn_heuristic_static.a HINTS ${CUDAToolkit_LIBRARY_DIR} /usr/lib/x86_64-linux-gnu)
    
    # CUDA math and compute libraries
    find_library(CUBLAS_STATIC libcublas_static.a HINTS ${CUDAToolkit_LIBRARY_DIR})
    find_library(CUBLASLT_STATIC libcublasLt_static.a HINTS ${CUDAToolkit_LIBRARY_DIR})
    find_library(CUFFT_STATIC libcufft_static.a HINTS ${CUDAToolkit_LIBRARY_DIR})
    find_library(CUFFT_STATIC_CULIBOS libcufft_static_nocallback.a HINTS ${CUDAToolkit_LIBRARY_DIR})
    find_library(CURAND_STATIC libcurand_static.a HINTS ${CUDAToolkit_LIBRARY_DIR})
    find_library(CUSPARSE_STATIC libcusparse_static.a HINTS ${CUDAToolkit_LIBRARY_DIR})
    find_library(CUSOLVER_STATIC libcusolver_static.a HINTS ${CUDAToolkit_LIBRARY_DIR})
    find_library(CUSOLVER_LAPACK_STATIC libcusolver_lapack_static.a HINTS ${CUDAToolkit_LIBRARY_DIR})
    find_library(CUSOLVER_METIS_STATIC libcusolver_metis_static.a HINTS ${CUDAToolkit_LIBRARY_DIR})
    find_library(NVJITLINK_STATIC libnvJitLink_static.a HINTS ${CUDAToolkit_LIBRARY_DIR})
    
    # Add CUDA runtime libraries
    if(CUDART_STATIC)
        list(APPEND EXT_STATIC_LIBS ${CUDART_STATIC})
        message(STATUS "Static link: CUDA runtime")
    endif()
    if(CULIBOS_STATIC)
        list(APPEND EXT_STATIC_LIBS ${CULIBOS_STATIC})
    endif()
    
    # Add cuDNN static libraries in correct order (wrapped in group for circular deps)
    list(APPEND EXT_STATIC_LIBS "-Wl,--start-group")
    if(CUDNN_OPS_STATIC)
        list(APPEND EXT_STATIC_LIBS ${CUDNN_OPS_STATIC})
        message(STATUS "Static link: cuDNN ops")
    endif()
    if(CUDNN_CNN_STATIC)
        list(APPEND EXT_STATIC_LIBS ${CUDNN_CNN_STATIC})
        message(STATUS "Static link: cuDNN cnn")
    endif()
    if(CUDNN_ADV_STATIC)
        list(APPEND EXT_STATIC_LIBS ${CUDNN_ADV_STATIC})
        message(STATUS "Static link: cuDNN adv")
    endif()
    if(CUDNN_ENGINES_RUNTIME_STATIC)
        list(APPEND EXT_STATIC_LIBS ${CUDNN_ENGINES_RUNTIME_STATIC})
        message(STATUS "Static link: cuDNN engines runtime")
    endif()
    if(CUDNN_ENGINES_PRECOMPILED_STATIC)
        list(APPEND EXT_STATIC_LIBS ${CUDNN_ENGINES_PRECOMPILED_STATIC})
        message(STATUS "Static link: cuDNN engines precompiled")
    endif()
    if(CUDNN_GRAPH_STATIC)
        list(APPEND EXT_STATIC_LIBS ${CUDNN_GRAPH_STATIC})
        message(STATUS "Static link: cuDNN graph")
    endif()
    if(CUDNN_HEURISTIC_STATIC)
        list(APPEND EXT_STATIC_LIBS ${CUDNN_HEURISTIC_STATIC})
        message(STATUS "Static link: cuDNN heuristic")
    endif()
    list(APPEND EXT_STATIC_LIBS "-Wl,--end-group")
    
    # Add CUDA math libraries
    if(CUBLAS_STATIC)
        list(APPEND EXT_STATIC_LIBS ${CUBLAS_STATIC})
        message(STATUS "Static link: cuBLAS")
    endif()
    if(CUBLASLT_STATIC)
        list(APPEND EXT_STATIC_LIBS ${CUBLASLT_STATIC})
        message(STATUS "Static link: cuBLASLt")
    endif()
    if(CUSOLVER_STATIC)
        list(APPEND EXT_STATIC_LIBS "-Wl,--start-group" ${CUSOLVER_STATIC})
        message(STATUS "Static link: cuSOLVER")
        
        if(CUSOLVER_LAPACK_STATIC)
            list(APPEND EXT_STATIC_LIBS ${CUSOLVER_LAPACK_STATIC})
            message(STATUS "Static link: cuSOLVER LAPACK")
        endif()
        if(CUSOLVER_METIS_STATIC)
            list(APPEND EXT_STATIC_LIBS ${CUSOLVER_METIS_STATIC})
            message(STATUS "Static link: cuSOLVER METIS")
        endif()
        
        list(APPEND EXT_STATIC_LIBS "-Wl,--end-group")
    endif()
    if(CUSPARSE_STATIC)
        list(APPEND EXT_STATIC_LIBS ${CUSPARSE_STATIC})
        message(STATUS "Static link: cuSPARSE")
    endif()
    if(CUFFT_STATIC)
        list(APPEND EXT_STATIC_LIBS ${CUFFT_STATIC})
        message(STATUS "Static link: cuFFT")
    endif()
    if(CURAND_STATIC)
        list(APPEND EXT_STATIC_LIBS ${CURAND_STATIC})
        message(STATUS "Static link: cuRAND")
    endif()
    if(NVJITLINK_STATIC)
        list(APPEND EXT_STATIC_LIBS ${NVJITLINK_STATIC})
        message(STATUS "Static link: nvJitLink")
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

# Link against LibTorch (static)
target_link_libraries(libtorch-starter PRIVATE torch)

# Find zlib and nvrtc (needed by cuDNN graph) and add to CUDA static libs
if(USE_CUDA)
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
endif()

# Link static CUDA libraries found earlier
if(USE_CUDA AND EXT_STATIC_LIBS)
    target_link_libraries(libtorch-starter PRIVATE ${EXT_STATIC_LIBS})
    # Add required system libraries for static CUDA runtime
    target_link_libraries(libtorch-starter PRIVATE rt dl pthread)
    message(STATUS "Total static CUDA libraries linked: ${EXT_STATIC_LIBS}")
endif()

# Set output directory and link flags
set_target_properties(libtorch-starter PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
    LINK_FLAGS "-static-libgcc -static-libstdc++ -Wl,--gc-sections -Wl,--strip-all -no-pie -Wl,--no-relax"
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
