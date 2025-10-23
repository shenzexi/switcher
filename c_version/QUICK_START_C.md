# Quick Start Guide - Switcher V2 C Version

## Install Dependencies

```bash
# Ubuntu/Debian
sudo apt-get install build-essential libcjson-dev

# CentOS/RHEL/Fedora
sudo dnf install gcc make cjson-devel

# macOS
brew install cjson

# Arch Linux
sudo pacman -S base-devel cjson
```

## Build

```bash
make
```

## Run

```bash
# With default config.json
./switcher

# With custom config
./switcher -c /path/to/config.json
```

## Example Config

Create or edit `config.json`:

```json
{
  "log_level": "info",
  "rules": [
    {
      "name": "web_forward",
      "listen": ":8080",
      "enable_regexp": false,
      "targets": [
        {
          "address": "127.0.0.1:80"
        }
      ]
    }
  ]
}
```

## Test

```bash
./test_c_version.sh
```

## Clean

```bash
make clean
```

## Documentation

- `README_C.md` - Full usage guide
- `INSTALL_C.md` - Detailed installation
- `PORTING_NOTES.md` - Technical details
- `C_VERSION_SUMMARY.md` - Project overview

## Features

✓ Multiple forwarding rules  
✓ Normal mode (retry targets sequentially)  
✓ Regex mode (match first packet)  
✓ IP blacklist  
✓ Log levels (debug, info, error)  
✓ Graceful shutdown  
✓ Multi-threaded  

## Need Help?

Check the main `README.md` for configuration examples and common protocol regex patterns.
