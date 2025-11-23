# LibTorch Starter Project

A minimal C++ starter project that builds and statically links LibTorch from source.

Why build from source instead of using the prebuilt packages (https://pytorch.org/get-started/locally/)? Two main reasons:

1. **Static Linking**  
    Prebuilt LibTorch distributions ship shared libraries with dynamic dependencies. That limits portability: a binary built on one machine may not run elsewhere unless the environment matches. Static linking produces a mostly self-contained executable that you can copy to similar Linux x86_64 systems. This also aids archival (within OS/arch constraints).

2. **Source Modification**  
    Building from source (added as a git submodule) makes it easy to patch or extend LibTorch when needed. Some adjustments are often required for specialized workflows.

## Status

✅ CPU-only static build working  
✅ CUDA build configured (Volta/Ampere)  
🚧 Pending: Cross-compilation (e.g. build on linux-amd64 for linux-aarch64)

## Setup

Clone with submodules:

```bash
git clone <your-repo-url>
cd libtorch-starter
git submodule update --init --recursive
```

If already cloned without submodules:

```bash
git submodule update --init --recursive
```

Note: Initializing submodules downloads 2–3GB.

## Building the Project

Ubuntu setup:

```bash
# Find latest gcc
GCC_VER=$(apt list 2>/dev/null | grep -E "^gcc-[0-9]+/" | cut -f1 -d/ | cut -f2 -d- | sort -nr | head -1)
echo "Latest GCC version: $GCC_VER"
sudo apt install -y g{cc,++}-$GCC_VER ninja-build build-essential
pip install "cmake<4"  # Latest 3.x CMake

# For CUDA builds: install CUDA Toolkit (see NVIDIA archive)
```

### CPU-Only Build

```bash
cmake -GNinja -Bbuild-cpu
cmake --build build-cpu -j
```

Resulting binary (~159MB) is mostly self-contained:

```bash
du -sh build-cpu/bin/libtorch-starter
ldd build-cpu/bin/libtorch-starter
```

### CUDA Build

PyTorch upstream does not fully support static linking of CUDA libs; a local patch is applied (copy `cmake/cuda.cmake` over `libs/pytorch/cmake/public/cuda.cmake`).

```bash
cmake -GNinja -Bbuild-cuda -DUSE_CUDA=ON
cmake --build build-cuda -j
```

Binary size (~2.2GB) reflects bundled transitive CUDA dependencies. This can still be smaller than a Python environment after `pip install torch`.

**CUDA Configuration**:
- Targets: Volta (7.0), Ampere (8.0, 8.6)
- Requires CUDA Toolkit 11.0+ and cuDNN

**Build Notes**:
- First build: 30–60+ minutes (depends on core count)
- Incremental rebuilds: seconds to minutes
- Use `-j` for all cores; reduce with `-j2` / `-j4` if memory constrained

## Running

```bash
./build-cpu/bin/libtorch-starter
```

## Configuration

Defaults (CPU-only):
- Static linking (`BUILD_SHARED_LIBS=OFF`)
- CUDA disabled (enable with `-DUSE_CUDA=ON`)
- Optional backends disabled (MKL-DNN, NNPACK, FBGEMM, etc.)
- Python bindings off (`BUILD_PYTHON=OFF`)
- Tests off (`BUILD_TEST=OFF`)
- Distributed training off (`USE_DISTRIBUTED=OFF`)

When `-DUSE_CUDA=ON`, only Volta and Ampere architectures are targeted. Edit `CMakeLists.txt` to adjust.

## Project Structure

```
libtorch-starter/
├── CMakeLists.txt
├── README.md
├── src/
│   └── main.cpp
└── libs/
     └── pytorch/   # PyTorch source (submodule)
```

## Troubleshooting

### Compiler not found
Install toolchain:
- Ubuntu/Debian: `sudo apt-get install build-essential cmake`

### Out of memory
Lower parallelism:
```bash
cmake --build . -j2
```

## Next Steps

Apache License 2.0.

- Edit `src/main.cpp` to explore LibTorch
- Add more sources under `src/`
- Reference C++ API docs: https://pytorch.org/cppdocs/
- Implement custom models in C++

## Acknowledgements

Developed with coding assistants in VS Code.

