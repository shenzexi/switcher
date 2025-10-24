# Quick Start Guide - Advanced Features

This guide will help you quickly get started with the advanced features of Switcher C version.

## Installation

### 1. Install Dependencies

**Ubuntu/Debian:**
```bash
sudo apt-get update
sudo apt-get install -y libcjson-dev libssl-dev build-essential
```

**CentOS/RHEL:**
```bash
sudo yum install -y cjson-devel openssl-devel gcc make
```

**macOS:**
```bash
brew install cjson openssl
```

### 2. Build

```bash
cd c_version
make clean
make
```

You should see:
```
gcc -Wall -Wextra -O2 -pthread -c main.c -o main.o
gcc -Wall -Wextra -O2 -pthread -c logger.c -o logger.o
...
gcc -Wall -Wextra -O2 -pthread -o switcher ... -lcjson -lssl -lcrypto
```

### 3. Verify

```bash
./switcher --help
ls -lh switcher  # Should be ~50KB
```

---

## Quick Examples

### Example 1: Basic HTTP Header Injection (5 minutes)

Create `quick_http.json`:
```json
{
  "log_level": "info",
  "rules": [
    {
      "name": "http-injector",
      "listen": "0.0.0.0:8080",
      "enable_regexp": true,
      "http_disguise": {
        "enabled": true,
        "headers": {
          "X-Forwarded-For": "1.2.3.4",
          "X-My-Header": "CustomValue"
        }
      },
      "targets": [
        {"address": "httpbin.org:80", "regexp": "GET"}
      ]
    }
  ]
}
```

Run:
```bash
./switcher --config quick_http.json &
curl http://localhost:8080/headers
# You should see your injected headers in the response
killall switcher
```

---

### Example 2: Time-Based Routing (5 minutes)

Create `quick_routing.json`:
```json
{
  "log_level": "info",
  "rules": [
    {
      "name": "time-router",
      "listen": "0.0.0.0:9000",
      "routing": {
        "enabled": true,
        "conditions": [
          {
            "target": "127.0.0.1:9001",
            "time_ranges": [
              {"start": "00:00", "end": "12:00"}
            ]
          },
          {
            "target": "127.0.0.1:9002",
            "time_ranges": [
              {"start": "12:00", "end": "23:59"}
            ]
          }
        ]
      },
      "targets": [
        {"address": "127.0.0.1:9999"}
      ]
    }
  ]
}
```

Test:
```bash
# Start backend servers
echo "Server 1" | nc -l 9001 &
echo "Server 2" | nc -l 9002 &

# Start proxy
./switcher --config quick_routing.json &

# Test (will route based on current time)
echo "test" | nc localhost 9000

# Check logs to see which backend was selected
killall switcher nc
```

---

### Example 3: Traffic Logging (5 minutes)

Create `quick_logging.json`:
```json
{
  "log_level": "info",
  "rules": [
    {
      "name": "logger",
      "listen": "0.0.0.0:8000",
      "traffic_log": {
        "enabled": true,
        "log_file": "quick_traffic.log",
        "log_content": true,
        "max_content_bytes": 512
      },
      "targets": [
        {"address": "example.com:80"}
      ]
    }
  ]
}
```

Test:
```bash
./switcher --config quick_logging.json &
sleep 1

# Send some traffic
echo -e "GET / HTTP/1.1\r\nHost: example.com\r\n\r\n" | nc localhost 8000

# Check the logs
cat quick_traffic.log
# You should see SESSION_START, DATA, and SESSION_END entries

killall switcher
rm quick_traffic.log
```

---

### Example 4: Combined Features (10 minutes)

Create `quick_combined.json`:
```json
{
  "log_level": "debug",
  "crypto_key": "my_secret_key_123",
  "rules": [
    {
      "name": "advanced-proxy",
      "listen": "0.0.0.0:8080",
      "enable_regexp": true,
      "http_disguise": {
        "enabled": true,
        "headers": {
          "X-Proxy": "Switcher-Advanced",
          "X-Forwarded-For": "203.0.113.1"
        }
      },
      "routing": {
        "enabled": true,
        "conditions": [
          {
            "target": "httpbin.org:80",
            "ip_ranges": [
              {"start": "127.0.0.1", "end": "127.255.255.255"}
            ]
          }
        ]
      },
      "traffic_log": {
        "enabled": true,
        "log_file": "combined_traffic.log",
        "log_content": true
      },
      "targets": [
        {"address": "httpbin.org:80", "regexp": "GET"}
      ]
    }
  ]
}
```

Test:
```bash
./switcher --config quick_combined.json &
sleep 2

# Send request
curl -v http://localhost:8080/headers

# Check what happened:
echo "=== Application Logs ==="
tail -20 /tmp/switcher.log  # Or wherever your logs go

echo "=== Traffic Logs ==="
cat combined_traffic.log

# You should see:
# 1. HTTP headers injected (in curl output)
# 2. Routing decision (in application logs)
# 3. Traffic session logged (in traffic log)
# 4. Crypto initialized (in application logs)

killall switcher
```

---

## Feature Checklist

After running the examples above, verify:

- [x] HTTP header injection works
- [x] Time-based routing works
- [x] Traffic logging works
- [x] Combined features work together
- [x] No crashes or memory leaks
- [x] Logs are readable and informative

---

## Troubleshooting

### Port Already in Use
```bash
# Find what's using the port
sudo lsof -i :8080

# Kill the process
sudo kill -9 <PID>
```

### Permission Denied
```bash
# Either run as root (for ports < 1024)
sudo ./switcher --config config.json

# Or use ports >= 1024
# Change "listen": "0.0.0.0:8080" in config
```

### Libraries Not Found
```bash
# Check what libraries are missing
ldd ./switcher

# Install missing libraries
sudo apt-get install libcjson-dev libssl-dev
```

### Compilation Errors
```bash
# Clean and rebuild
make clean
make

# Check gcc version (need >= 5.0)
gcc --version
```

---

## Next Steps

1. **Read Full Documentation**
   - `ADVANCED_FEATURES.md` - Detailed feature descriptions
   - `FEATURES_SUMMARY.md` - Complete technical summary
   - `TEST_FEATURES.md` - Comprehensive testing guide

2. **Explore Configuration**
   - See `config_advanced.json` for full example
   - Experiment with different settings
   - Try combining multiple features

3. **Performance Testing**
   - Benchmark with your workload
   - Monitor resource usage
   - Tune for your use case

4. **Production Deployment**
   - Review security warnings
   - Set up log rotation
   - Configure monitoring
   - Test failover scenarios

---

## Common Use Cases

### Development Proxy
```json
{
  "http_disguise": {"enabled": true, "headers": {...}},
  "traffic_log": {"enabled": true, "log_content": true}
}
```

### Load Balancer
```json
{
  "routing": {
    "enabled": true,
    "conditions": [
      {"target": "backend1:80", "time_ranges": [...]},
      {"target": "backend2:80", "time_ranges": [...]}
    ]
  }
}
```

### Security Testing
```json
{
  "tls_disguise": {"enabled": true, "common_name": "test.com"},
  "traffic_log": {"enabled": true}
}
```

---

## Getting Help

1. Check logs: Enable `"log_level": "debug"`
2. Read error messages carefully
3. Verify configuration syntax with JSON validator
4. Test each feature separately first
5. Check GitHub issues for similar problems

---

## Performance Tips

1. **For High Traffic:**
   - Disable `log_content` in traffic_log
   - Use `log_level: "error"` or `"info"`
   - Consider SSD for log files

2. **For Low Latency:**
   - Disable features you don't need
   - Use simpler routing rules
   - Keep regex patterns simple

3. **For Memory Efficiency:**
   - Limit `max_content_bytes` in traffic_log
   - Set up log rotation
   - Monitor with `top` or `htop`

---

## Configuration Tips

1. **Start Simple:** Begin with one feature at a time
2. **Test Locally:** Use 127.0.0.1 for initial testing
3. **Validate JSON:** Use `jq` or online validator
4. **Backup Configs:** Keep working configurations
5. **Document Changes:** Comment your config strategy

---

## Success Indicators

You've successfully set up advanced features if:

✅ Program starts without errors  
✅ Logs show feature initialization  
✅ Traffic flows through proxy  
✅ Features work as expected  
✅ No memory leaks (check with valgrind)  
✅ Performance is acceptable  

---

## Quick Reference

### Start Proxy
```bash
./switcher --config config.json
```

### Background Mode
```bash
./switcher --config config.json > /dev/null 2>&1 &
```

### Stop Proxy
```bash
killall switcher
# or
kill <PID>
```

### Check Status
```bash
ps aux | grep switcher
netstat -tlnp | grep switcher
```

### View Logs
```bash
tail -f traffic.log
tail -f /var/log/syslog | grep switcher
```

---

## Example Session

Complete example session from start to finish:

```bash
# 1. Build
cd c_version
make clean && make

# 2. Create config
cat > demo.json << 'EOF'
{
  "log_level": "info",
  "crypto_key": "demo_key",
  "rules": [{
    "name": "demo",
    "listen": "0.0.0.0:8080",
    "enable_regexp": true,
    "http_disguise": {
      "enabled": true,
      "headers": {"X-Demo": "Works!"}
    },
    "traffic_log": {
      "enabled": true,
      "log_file": "demo.log"
    },
    "targets": [
      {"address": "httpbin.org:80", "regexp": "GET"}
    ]
  }]
}
EOF

# 3. Start proxy
./switcher --config demo.json &
PROXY_PID=$!

# 4. Wait for startup
sleep 2

# 5. Test
curl http://localhost:8080/headers

# 6. Check logs
cat demo.log

# 7. Cleanup
kill $PROXY_PID
rm demo.json demo.log
```

Expected output: You should see your X-Demo header in the httpbin response.

---

## Congratulations! 🎉

You've successfully set up and tested the advanced features of Switcher C version.

For more information, see the full documentation in:
- `ADVANCED_FEATURES.md`
- `FEATURES_SUMMARY.md`
- `TEST_FEATURES.md`
