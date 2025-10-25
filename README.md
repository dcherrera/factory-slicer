# factory-slicer

**Open-source 3D slicing service extracted from OrcaSlicer**

[![License: AGPL v3](https://img.shields.io/badge/License-AGPL%20v3-blue.svg)](https://www.gnu.org/licenses/agpl-3.0)

## Overview

`factory-slicer` is a command-line 3D slicing tool that converts STL/3MF files into G-code. It's based on the proven [OrcaSlicer](https://github.com/SoftFever/OrcaSlicer) libslic3r engine.

This project is the open-source slicing component of **Factory** - a print farm management system for [americanmade.market](https://americanmade.market).

## Features

- **Fast slicing**: Multi-threaded slicing engine
- **Multiple formats**: STL, 3MF input
- **Profile-based**: JSON configuration files
- **Cost estimation**: Material usage and time predictions
- **Battle-tested**: Based on OrcaSlicer's proven algorithms

## Installation

### From Source

```bash
# Clone repository
git clone https://github.com/americanmade-market/factory-slicer.git
cd factory-slicer

# Build dependencies (first time only)
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
cmake --build . --config Release

# Binary will be at: build/factory-slicer
```

### From Docker

```bash
docker pull americanmade/factory-slicer:latest
docker run -v $(pwd):/work americanmade/factory-slicer \
  /work/model.stl /work/profile.json /work/output.gcode
```

## Usage

### Basic Usage

```bash
factory-slicer input.stl config.json output.gcode
```

### With Profile

```bash
factory-slicer model.stl profiles/pla-standard.json output.gcode
```

### Example Profile (profiles/pla.json)

```json
{
  "filament_type": "PLA",
  "nozzle_diameter": 0.4,
  "layer_height": 0.2,
  "perimeters": 2,
  "top_solid_layers": 4,
  "bottom_solid_layers": 3,
  "fill_density": 15,
  "fill_pattern": "grid",
  "nozzle_temperature": 210,
  "bed_temperature": 60,
  "print_speed": 60
}
```

## Architecture

```
factory-slicer
├── src/
│   ├── main.cpp              # CLI entry point
│   └── libslic3r/            # Core slicing engine (from OrcaSlicer)
│       ├── Print.cpp         # Slicing orchestration
│       ├── GCode/            # G-code generation
│       ├── Fill/             # Infill patterns
│       └── Format/           # File I/O (STL, 3MF)
├── profiles/                 # Preset profiles
├── tests/                    # Test files
└── CMakeLists.txt
```

## API (gRPC - Coming Soon)

```protobuf
service Slicer {
  rpc Slice(SliceRequest) returns (SliceResponse);
}

message SliceRequest {
  string stl_url = 1;
  string profile_json = 2;
}

message SliceResponse {
  string gcode_url = 1;
  PrintStats stats = 2;
}
```

## Development

### Build from OrcaSlicer

This project extracts `libslic3r` from OrcaSlicer:

```bash
# 1. Clone OrcaSlicer
git clone https://github.com/SoftFever/OrcaSlicer.git

# 2. Copy libslic3r
cp -r OrcaSlicer/src/libslic3r factory-slicer/src/

# 3. Build factory-slicer
cd factory-slicer && mkdir build && cd build
cmake .. && make
```

### Running Tests

```bash
cd build
ctest --output-on-failure
```

## License

**AGPL v3** - This project is licensed under the GNU Affero General Public License v3.

This is required because it's derived from [OrcaSlicer](https://github.com/SoftFever/OrcaSlicer), which is AGPL v3.

### What this means:
- ✅ You can use it commercially
- ✅ You can modify it
- ✅ You must share your modifications
- ✅ If you run it as a service, you must provide source code to users

See [LICENSE](LICENSE) for details.

## Credits

- **OrcaSlicer**: https://github.com/SoftFever/OrcaSlicer
- **PrusaSlicer**: https://github.com/prusa3d/PrusaSlicer
- **Slic3r**: Original project by Alessandro Ranellucci

## Support

- **Issues**: https://github.com/americanmade-market/factory-slicer/issues
- **Discussions**: https://github.com/americanmade-market/factory-slicer/discussions
- **Documentation**: https://docs.americanmade.market/factory-slicer

## Contributing

Contributions welcome! Please see [CONTRIBUTING.md](CONTRIBUTING.md).

### Development Status

- [x] Extract libslic3r from OrcaSlicer
- [x] CLI tool
- [ ] JSON profile parsing
- [ ] Cost estimation
- [ ] gRPC server
- [ ] Docker container
- [ ] Optimization pass

---

**Part of the Factory ecosystem** • [Factory Platform](https://americanmade.market) • [Documentation](https://docs.americanmade.market)
