# LibTorch Starter Project

A minimal C++ starter project that builds and statically links against LibTorch from source (CPU-only).

## Status

✅ **Working**: CPU-only build with static linking  
✅ **Configured**: CUDA build (Volta/Ampere architectures)  
🚧 **In Progress/TODO**: Cross-compilation for ARM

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
- **For CUDA builds**: CUDA Toolkit 11.0+ and cuDNN 8.0+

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

Ubuntu setup
```bash
# find the latest version of gcc for this platform
GCC_VER=$(apt list | grep -E "^gcc-[0-9]+/" | cut -f1 -d/ | cut -f2 -d- | sort -nr | head -1)

echo "Latest GCC version: $GCC_VER"
sudo apt install -y g{cc,++}-$GCC_VER ninja-build build-essential

pip install "cmake<4"   # latest 3.x cmake

# for cuda build; install cuda toolkit
# Follow instructions at https://developer.nvidia.com/cuda-toolkit-archive
```

This project builds LibTorch from source with minimal dependencies. Default build is CPU-only with no CUDA support.

### CPU-Only Build

```bash
cmake -GNinja -Bbuild-cpu 
cmake --build build-cpu -j
```

The output binary is about 159MB and it has statically linked all but a few system libs (i.e., a self-contained exe)

```bash
du -sh build-cpu/bin/libtorch-starter 
159M    build-cpu/bin/libtorch-starter

ldd build-cpu/bin/libtorch-starter 
    linux-vdso.so.1 (0x00007fff3d5cb000)
    libm.so.6 => /lib/x86_64-linux-gnu/libm.so.6 (0x00007f8da46f7000)
    libc.so.6 => /lib/x86_64-linux-gnu/libc.so.6 (0x00007f8da44ce000)
    /lib64/ld-linux-x86-64.so.2 (0x00007f8da47eb000)
```

### CUDA Build

```bash
cmake -GNinja -Bbuild-cuda -DUSE_CUDA=ON
cmake --build build-cuda -j
```


**CUDA Configuration**:
- Targets Volta (7.0) and Ampere (8.0, 8.6) architectures only
- Requires CUDA Toolkit 11.0+ and cuDNN
- CMake automatically handles header generation and PyTorch build system quirks

**Build Notes**:
- First build: **30-60+ minutes** depending on number of CPU cores you use for compilation.
- Subsequent builds are incremental (seconds to minutes)
- Use `-j` for all CPU cores, or `-j2`/`-j4` if low on memory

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

Default configuration (CPU-only):
- **Static linking** (`BUILD_SHARED_LIBS=OFF`)
- **No CUDA support** (default, enable with `-DUSE_CUDA=ON`)
- **No optional backends** (MKL-DNN, NNPACK, FBGEMM, etc.)
- **No Python bindings** (`BUILD_PYTHON=OFF`)
- **No tests** (`BUILD_TEST=OFF`)
- **No distributed training** (`USE_DISTRIBUTED=OFF`)

CUDA builds target **Volta (7.0) and Ampere (8.0, 8.6)** architectures only to reduce build time and binary size. Edit the CmakeLists to update the target architectures.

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


### Out of memory during build
Reduce parallel jobs:
```bash
cmake --build . -j2  # Use only 2 cores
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


## What's Next?

- Modify `src/main.cpp` to experiment with LibTorch APIs
- Add more source files to `src/` and update `CMakeLists.txt`
- Explore PyTorch C++ API documentation: https://pytorch.org/cppdocs/
- Build your own neural network models in C++