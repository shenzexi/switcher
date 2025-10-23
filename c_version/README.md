# Switcher V2 - C Implementation

This directory contains the C language implementation of Switcher V2.

## Quick Start

```bash
# Install dependencies (Ubuntu/Debian)
sudo apt-get install build-essential libcjson-dev

# Build
make

# Run
./switcher -c ../config.json
```

## Documentation

- **QUICK_START_C.md** - Quick start guide
- **README_C.md** - Full usage documentation
- **INSTALL_C.md** - Detailed installation instructions
- **PORTING_NOTES.md** - Technical porting details from Go to C
- **C_VERSION_SUMMARY.md** - Project overview and statistics
- **VERSION_INFO.md** - Comparison with Go version

## Features

The C version provides 100% feature parity with the Go version:

✓ Multi-rule TCP port forwarding  
✓ Normal mode (sequential target retry)  
✓ Regex mode (first packet inspection)  
✓ IP blacklist support  
✓ Configurable log levels  
✓ Graceful shutdown handling  
✓ Multi-threaded concurrent connections  

## Building

```bash
make              # Compile
make clean        # Clean build artifacts
```

## Testing

```bash
./test_c_version.sh
```

## Configuration

Uses the same `config.json` format as the Go version. See the parent directory's `README.md` for configuration documentation.

## Dependencies

- **gcc** - C compiler
- **pthread** - POSIX threads (usually built-in)
- **cJSON** - JSON parsing library (libcjson-dev)

## License

BSD 3-Clause License (same as the Go version)
