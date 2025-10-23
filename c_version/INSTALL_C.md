# Installation Guide for Switcher V2 (C Version)

## Prerequisites

### Required Tools
- GCC compiler (or compatible C compiler)
- Make build tool
- Git (for cloning the repository)

### Required Libraries
- pthread (usually included with system)
- cJSON library for JSON parsing

## Installation Instructions

### Ubuntu / Debian

```bash
# Install build tools and dependencies
sudo apt-get update
sudo apt-get install build-essential libcjson-dev

# Clone and build
git clone <repository-url>
cd switcher
git checkout port-to-c
make

# Run
./switcher -c config.json
```

### CentOS / RHEL / Fedora

```bash
# Install build tools and dependencies
sudo yum install gcc make cjson-devel
# OR for newer versions:
sudo dnf install gcc make cjson-devel

# Clone and build
git clone <repository-url>
cd switcher
git checkout port-to-c
make

# Run
./switcher -c config.json
```

### Arch Linux

```bash
# Install build tools and dependencies
sudo pacman -S base-devel cjson

# Clone and build
git clone <repository-url>
cd switcher
git checkout port-to-c
make

# Run
./switcher -c config.json
```

### macOS

```bash
# Install Homebrew if not already installed
/bin/bash -c "$(curl -fsSL https://raw.githubusercontent.com/Homebrew/install/HEAD/install.sh)"

# Install dependencies
brew install cjson

# Clone and build
git clone <repository-url>
cd switcher
git checkout port-to-c
make

# Run
./switcher -c config.json
```

### Alpine Linux

```bash
# Install build tools and dependencies
apk add gcc make musl-dev cjson-dev

# Clone and build
git clone <repository-url>
cd switcher
git checkout port-to-c
make

# Run
./switcher -c config.json
```

## Manual Installation of cJSON

If cJSON is not available in your package manager:

```bash
# Clone cJSON repository
git clone https://github.com/DaveGamble/cJSON.git
cd cJSON

# Build and install
mkdir build
cd build
cmake ..
make
sudo make install
sudo ldconfig  # On Linux

# Then return to switcher directory and build
cd ../../switcher
make
```

## Verification

After building, verify the installation:

```bash
# Check if binary exists
ls -lh ./switcher

# Test basic functionality
./test_c_version.sh

# Run with default config
./switcher
```

## Installation as System Service

### systemd (Linux)

Create `/etc/systemd/system/switcher.service`:

```ini
[Unit]
Description=Switcher TCP Port Forwarder
After=network.target

[Service]
Type=simple
User=nobody
WorkingDirectory=/opt/switcher
ExecStart=/opt/switcher/switcher -c /opt/switcher/config.json
Restart=on-failure
RestartSec=5s

[Install]
WantedBy=multi-user.target
```

Install and start:

```bash
# Copy files
sudo mkdir -p /opt/switcher
sudo cp switcher config.json /opt/switcher/
sudo chown -R nobody:nogroup /opt/switcher

# Enable and start service
sudo systemctl daemon-reload
sudo systemctl enable switcher
sudo systemctl start switcher
sudo systemctl status switcher
```

## Troubleshooting

### Missing cJSON

**Error:** `fatal error: cjson/cJSON.h: No such file or directory`

**Solution:** Install libcjson-dev (or equivalent for your distribution)

### Permission Denied on Ports < 1024

**Error:** `Failed to bind to :80`

**Solution:** Either:
1. Run as root: `sudo ./switcher -c config.json`
2. Use setcap: `sudo setcap 'cap_net_bind_service=+ep' ./switcher`
3. Use ports >= 1024 in configuration

### Compilation Warnings

The code is compiled with `-Wall -Wextra` flags. Any warnings should be fixed, but the program may still work.

## Uninstallation

```bash
# Stop service if installed
sudo systemctl stop switcher
sudo systemctl disable switcher

# Remove files
sudo rm /etc/systemd/system/switcher.service
sudo rm -rf /opt/switcher

# Clean build directory
cd /path/to/switcher
make clean
```

## Next Steps

After installation:

1. Edit `config.json` for your forwarding rules
2. Read `README_C.md` for configuration details
3. Check `PORTING_NOTES.md` for implementation details

## Getting Help

- Check the main `README.md` for usage examples
- Review configuration in `config.json`
- See `PORTING_NOTES.md` for technical details
- Report issues on the project repository
