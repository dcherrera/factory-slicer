# Building Factory Slicer

## Prerequisites

### macOS

Factory Slicer uses the dependencies built by OrcaSlicer. You need to build OrcaSlicer's dependencies first.

```bash
cd ~/Projects/OrcaSlicer
./build_release_macos.sh -d
```

This will take about 30-60 minutes on first run and builds all required dependencies:
- Boost, TBB, Eigen3
- CGAL, OpenCV
- OpenCASCADE (OCCT)
- wxWidgets (not used by factory-slicer, but built by OrcaSlicer deps)
- OpenVDB, libnoise
- And many more...

## Building Factory Slicer

### Quick Build

```bash
cd ~/Projects/factory-slicer
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j$(sysctl -n hw.ncpu)
```

### Build Options

```bash
# Use OrcaSlicer dependencies (default: ON)
cmake .. -DFACTORY_SLICER_USE_ORCA_DEPS=ON

# Static linking (default: ON)
cmake .. -DFACTORY_SLICER_STATIC=ON

# Debug build
cmake .. -DCMAKE_BUILD_TYPE=Debug

# Specify architecture (Apple Silicon)
cmake .. -DCMAKE_OSX_ARCHITECTURES=arm64

# Specify architecture (Intel)
cmake .. -DCMAKE_OSX_ARCHITECTURES=x86_64

# Universal binary
cmake .. -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"
```

### Xcode Project

```bash
cd ~/Projects/factory-slicer
mkdir build-xcode && cd build-xcode
cmake .. -G Xcode
open FactorySlicer.xcodeproj
```

### Build without OrcaSlicer Dependencies

If you want to use system libraries or your own dependencies:

```bash
cmake .. -DFACTORY_SLICER_USE_ORCA_DEPS=OFF
```

Make sure these are installed via Homebrew:
```bash
brew install boost tbb eigen cgal opencv
```

## Testing

After building, test with a simple STL file:

```bash
# From build directory
./factory-slicer ../test/cube.stl -v
```

Or create a test cube:

```bash
# The binary is in build/factory-slicer
./factory-slicer /path/to/model.stl -o output.gcode -v
```

## Installation

```bash
# From build directory
sudo make install
```

This installs:
- Binary: `/usr/local/bin/factory-slicer`
- Profiles: `/usr/local/share/factory-slicer/profiles/` (if any exist)

## Troubleshooting

### CMake can't find dependencies

Make sure OrcaSlicer dependencies are built:
```bash
ls ~/Projects/OrcaSlicer/deps/build/arm64/OrcaSlicer_dep/usr/local
```

If the directory doesn't exist, build OrcaSlicer dependencies first.

### Linking errors

Try cleaning and rebuilding:
```bash
cd build
rm -rf *
cmake .. -DCMAKE_BUILD_TYPE=Release
make clean
make -j$(sysctl -n hw.ncpu)
```

### Architecture mismatch

Make sure you're building for the same architecture as OrcaSlicer dependencies:
```bash
# Check current architecture
uname -m

# For Apple Silicon (M1/M2/M3)
cmake .. -DCMAKE_OSX_ARCHITECTURES=arm64

# For Intel
cmake .. -DCMAKE_OSX_ARCHITECTURES=x86_64
```

## Development

### Debugging

```bash
# Debug build
cmake .. -DCMAKE_BUILD_TYPE=Debug
make

# Run with lldb
lldb ./factory-slicer
(lldb) run test.stl
```

### Code Changes

After modifying source files:
```bash
cd build
make -j$(sysctl -n hw.ncpu)
```

CMake automatically detects changes to:
- src/main.cpp
- src/libslic3r/**/*.cpp
- CMakeLists.txt

### Syncing with OrcaSlicer

To pull in new features from OrcaSlicer:

```bash
./sync-upstream.sh
```

Then rebuild:
```bash
cd build
make clean
make -j$(sysctl -n hw.ncpu)
```

See [SYNC.md](SYNC.md) for more details on syncing with upstream.

## Performance

### Build Time

- First build (with all deps from OrcaSlicer): ~5 minutes
- Incremental builds: ~30 seconds
- Clean rebuild: ~3 minutes

### Runtime Performance

factory-slicer uses the same high-performance libslic3r engine as OrcaSlicer:
- Multi-threaded slicing (TBB)
- Optimized algorithms
- Efficient memory usage

Expected slicing times (varies by model complexity):
- Small model (<1 MB STL): 1-5 seconds
- Medium model (1-10 MB): 5-30 seconds
- Large model (>10 MB): 30+ seconds
