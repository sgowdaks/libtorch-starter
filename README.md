# LibTorch Starter Project

A minimal C++ starter project that builds and statically links against LibTorch from source (CPU-only).

## Status

✅ **Working**: CPU-only build with static linking  
🚧 **In Progress**: Cross-compilation and CUDA support

## TODOs

1. **Cross-compile to ARM** for Raspberry Pi/Orange Pi SBCs
2. **Compile and static link CUDA libs** for server deployments

## Prerequisites

- CMake 3.18 or later
- C++17 compatible compiler (GCC 7+, Clang 5+, MSVC 2019+)
- Git (for submodules)
- Build essentials (make, ninja, etc.)
- **At least 8GB RAM** (16GB+ recommended)
- **At least 20GB free disk space**

## Setup

1. **Clone the repository with submodules**:

```bash
git clone <your-repo-url>
cd libtorch-starter
git submodule update --init --recursive
```

If you already cloned without submodules:

```bash
git submodule update --init --recursive
```

**Note**: Initializing submodules will download approximately 2-3GB of data.

## Building the Project

This project builds LibTorch from source with minimal dependencies (CPU-only, no CUDA, no optional features).

###  Build Steps

```bash
# Create build directory
mkdir build
cd build

# Configure with CMake
cmake ..

# Build (this will take 30-60+ minutes on first build)
cmake --build . -j
```

**Important Notes**:
- The first build will take **30-60+ minutes** (or longer on slower machines) as it compiles PyTorch from source
- Subsequent builds will be incremental and much faster (seconds to minutes)
- Use `-j` without a number to use all available CPU cores
- If you run out of memory, use `-j2` or `-j4` to limit parallel jobs

### Alternative: Using Pre-built LibTorch

If you don't want to build from source, you can download pre-built LibTorch binaries:

1. Download from https://pytorch.org/get-started/locally/ (select C++/LibTorch, CPU)
2. Extract the archive
3. Modify `CMakeLists.txt` to use `find_package(Torch REQUIRED)` instead of `add_subdirectory`
4. Set `Torch_DIR` when configuring: `cmake -DTorch_DIR=/path/to/libtorch/share/cmake/Torch ..`

## Running the Application

```bash
./build/bin/libtorch-starter
```

Expected output:
```
LibTorch Starter Project
========================

Random 3x4 tensor:
 0.5414  0.4792  0.7358  0.2893
 0.5388  0.4226  0.4456  0.7246
 0.0345  0.8487  0.6229  0.9383
[ CPUFloatType{3,4} ]

Tensor multiplied by 2:
 1.0828  0.9584  1.4716  0.5787
 1.0776  0.8451  0.8912  1.4492
 0.0690  1.6974  1.2459  1.8766
[ CPUFloatType{3,4} ]

CUDA available: No

Linear layer output (3x2):
-0.3161  0.0046
-0.3716  0.2984
-0.3352  0.2353
[ CPUFloatType{3,2} ]

LibTorch is working correctly!
```

## Configuration

The CMakeLists.txt is configured for a minimal CPU-only build with:
- **Static linking** (`BUILD_SHARED_LIBS=OFF`)
- **No CUDA support** (`USE_CUDA=OFF`)
- **No optional backends** (MKL-DNN, NNPACK, FBGEMM, etc.)
- **No Python bindings** (`BUILD_PYTHON=OFF`)
- **No tests** (`BUILD_TEST=OFF`)
- **No distributed training** (`USE_DISTRIBUTED=OFF`)
- **No Kineto profiler** (`USE_KINETO=OFF`)

This configuration significantly reduces build time and binary size.

## Project Structure

```
libtorch-starter/
├── CMakeLists.txt          # Main build configuration
├── README.md               # This file
├── src/
│   └── main.cpp           # Sample LibTorch application
└── libs/
    └── pytorch/           # PyTorch source code (submodule)
```

## Troubleshooting

### Build fails with "No CMAKE_CXX_COMPILER could be found"
Install build tools:
- Ubuntu/Debian: `sudo apt-get install build-essential cmake`
- Fedora/RHEL: `sudo dnf install gcc-c++ cmake`
- macOS: `xcode-select --install`

### Out of memory during build
Reduce parallel jobs:
```bash
cmake --build . -j2  # Use only 2 cores
```

Or add swap space (Linux):
```bash
sudo fallocate -l 8G /swapfile
sudo chmod 600 /swapfile
sudo mkswap /swapfile
sudo swapon /swapfile
```

### Build takes too long
This is normal. Building PyTorch from source is resource-intensive. Consider:
- Using pre-built LibTorch binaries instead
- Building on a machine with more CPU cores
- Using ccache: `sudo apt-get install ccache`

### Submodule is empty
Run: `git submodule update --init --recursive`

### AVX2 compilation error
The project is configured to enable AVX2 optimizations. The CMakeLists.txt sets `CAFFE2_PERF_WITH_AVX2=ON`.

## Clean Build

To start fresh:
```bash
rm -rf build
mkdir build
cd build
cmake ..
cmake --build . -j
```

## What's Next?

- Modify `src/main.cpp` to experiment with LibTorch APIs
- Add more source files to `src/` and update `CMakeLists.txt`
- Explore PyTorch C++ API documentation: https://pytorch.org/cppdocs/
- Build your own neural network models in C++
