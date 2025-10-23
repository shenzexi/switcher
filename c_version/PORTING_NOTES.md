# Switcher V2 - Go to C Porting Notes

## Overview

This document describes the porting of Switcher V2 from Go to C, maintaining feature parity with the original implementation.

## Architecture Mapping

### Go → C File Structure

| Go Files | C Files | Purpose |
|----------|---------|---------|
| main.go | main.c | Program entry point, thread management |
| config.go | config.c, config.h | Configuration parsing and validation |
| core.go | core.c, core.h | TCP connection handling and forwarding |
| logrus (external) | logger.c, logger.h | Logging functionality |

## Library Dependencies

### Go Libraries → C Libraries

| Go Library | C Library | Purpose |
|------------|-----------|---------|
| encoding/json | cJSON | JSON parsing |
| regexp | POSIX regex.h | Regular expression matching |
| sync | pthread | Thread synchronization |
| net | sys/socket.h, arpa/inet.h | Network I/O |
| logrus | Custom logger | Structured logging |

## Key Implementation Differences

### 1. Concurrency Model

**Go:**
- Uses goroutines with `go` keyword
- WaitGroup for synchronization
- Automatic goroutine management

**C:**
- Uses pthread library
- Manual thread creation and joining
- Explicit thread detachment for connection handlers

### 2. Memory Management

**Go:**
- Automatic garbage collection
- No manual memory management

**C:**
- Manual malloc/free
- Explicit cleanup in `config_free()`
- Memory leaks prevented by careful tracking

### 3. Error Handling

**Go:**
- Multiple return values (value, error)
- `if err != nil` pattern

**C:**
- Return codes and NULL pointers
- Check return values explicitly
- Error logging instead of error propagation

### 4. String Handling

**Go:**
- Immutable strings
- Built-in string functions

**C:**
- Character arrays (char*)
- Manual string duplication with strdup()
- Careful buffer management

### 5. JSON Parsing

**Go:**
```go
json.Unmarshal(buf, &config)
```

**C:**
```c
cJSON *root = cJSON_Parse(content);
cJSON *item = cJSON_GetObjectItem(root, "key");
```

### 6. Regular Expressions

**Go:**
```go
r, err := regexp.Compile(pattern)
r.Match(data)
```

**C:**
```c
regex_t regexp;
regcomp(&regexp, pattern, REG_EXTENDED | REG_NOSUB);
regexec(&regexp, data, 0, NULL, 0);
regfree(&regexp);
```

### 7. Network I/O

**Go:**
- High-level net.Dial, net.Listen
- io.Copy for data transfer

**C:**
- Low-level socket(), bind(), listen(), accept()
- Manual recv()/send() loops
- Explicit shutdown() for half-close

## Feature Parity

All features from the Go version are implemented:

✓ Multiple forwarding rules
✓ Normal mode (sequential target retry)
✓ Regex mode (first packet inspection)
✓ IP blacklist
✓ Configurable timeouts
✓ Log levels (debug, info, error)
✓ Signal handling (SIGINT, SIGTERM)
✓ Concurrent connection handling

## Performance Considerations

### Go Version
- Lightweight goroutines
- Efficient garbage collection
- Higher memory overhead per connection

### C Version
- Heavier pthread threads
- Manual memory management overhead
- Lower memory footprint
- Potentially faster raw I/O

## Building

### Go Version
```bash
go build
```

### C Version
```bash
make
```

## Configuration

Both versions use the same `config.json` format, ensuring seamless migration.

## Testing

A test script `test_c_version.sh` is provided to verify:
1. Compilation
2. Binary creation
3. Configuration loading
4. Basic operation

## Known Limitations

### Regex Differences

POSIX ERE (C) vs Go regex:
- Some Go regex features may not be available in POSIX ERE
- Character class shorthand may differ
- Most common patterns (HTTP, SSH, SSL) work identically

### Platform Support

**Go:** Cross-platform by design

**C:** Requires POSIX-compliant system (Linux, macOS, BSD, etc.)

## Migration Guide

To switch from Go to C version:

1. Install dependencies:
   ```bash
   sudo apt-get install build-essential libcjson-dev  # Ubuntu/Debian
   ```

2. Compile:
   ```bash
   make
   ```

3. Run (same command line interface):
   ```bash
   ./switcher -c config.json
   ```

No configuration changes needed!

## Development Notes

### Adding New Features

When adding features to both versions:

1. **Go:** Add to appropriate .go file
2. **C:** 
   - Update corresponding .h file with declarations
   - Implement in .c file
   - Don't forget to free allocated memory
   - Update Makefile if adding new files

### Debugging

**Go:**
```bash
go build -gcflags="all=-N -l"
dlv debug
```

**C:**
```bash
make CFLAGS="-g -O0"
gdb ./switcher
```

## Maintainability

Both versions are maintained in parallel to serve different use cases:

- **Go version:** Easier deployment, better for cloud/container environments
- **C version:** Lower resource usage, better for embedded systems

## License

Both versions maintain the BSD 3-Clause License.
