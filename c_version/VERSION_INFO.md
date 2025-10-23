# Switcher V2 - Version Information

This repository contains **two implementations** of Switcher V2:

## 🔵 Go Version (Original)

**Files:**
- `main.go`, `config.go`, `core.go`
- `go.mod`, `go.sum`

**Documentation:**
- See main `README.md`

**Build:**
```bash
go build
```

**Advantages:**
- Easy deployment
- Cross-platform
- Single binary
- No external dependencies

## 🔴 C Version (New)

**Files:**
- `main.c`, `logger.c`, `config.c`, `core.c`
- `logger.h`, `config.h`, `core.h`
- `Makefile`

**Documentation:**
- `QUICK_START_C.md` - Quick start guide
- `README_C.md` - Full usage
- `INSTALL_C.md` - Installation instructions
- `PORTING_NOTES.md` - Technical details
- `C_VERSION_SUMMARY.md` - Overview

**Build:**
```bash
make
```

**Advantages:**
- Lower memory footprint
- Faster I/O operations
- No garbage collection overhead
- Ideal for embedded systems

## Feature Comparison

| Feature | Go Version | C Version |
|---------|-----------|-----------|
| Multi-rule forwarding | ✓ | ✓ |
| Normal mode | ✓ | ✓ |
| Regex mode | ✓ | ✓ |
| IP blacklist | ✓ | ✓ |
| Log levels | ✓ | ✓ |
| Graceful shutdown | ✓ | ✓ |
| Concurrent connections | ✓ | ✓ |
| Configuration format | Same JSON | Same JSON |

## Configuration

**Both versions use the same `config.json` format!**

You can switch between implementations without changing your configuration.

## When to Use Which?

### Use Go Version If:
- ✓ You need easy cross-platform deployment
- ✓ You prefer simpler build process
- ✓ You're deploying to cloud/containers
- ✓ You want easier maintenance

### Use C Version If:
- ✓ You need minimal memory usage
- ✓ You're on embedded Linux
- ✓ You need maximum performance
- ✓ You have strict resource constraints

## Quick Start

### Go Version
```bash
go build
./switcher -c config.json
```

### C Version
```bash
make
./switcher -c config.json
```

## Testing

### Go Version
```bash
go test ./...
```

### C Version
```bash
./test_c_version.sh
```

## Both Versions Are Production Ready! 🚀

Choose the one that fits your needs best.
