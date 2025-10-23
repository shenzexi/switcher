# Switcher V2 - Available Versions

This repository contains **two implementations** of Switcher V2:

## 🟢 Go Version (Main)

Located in the root directory.

**Quick Start:**
```bash
go build
./switcher -c config.json
```

**Documentation:** See main `README.md`

## 🔴 C Version (Alternative)

Located in the `c_version/` directory.

**Quick Start:**
```bash
cd c_version
make
./switcher -c ../config.json
```

**Documentation:** See `c_version/README.md` and related docs

## Feature Parity

Both versions implement the same features and use the same `config.json` format.

## Choose Your Version

- **Go version**: Recommended for most users (easier deployment, cross-platform)
- **C version**: For embedded systems or when minimal resource usage is critical

See `c_version/VERSION_INFO.md` for detailed comparison.
