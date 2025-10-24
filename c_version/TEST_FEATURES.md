# Testing Advanced Features

This guide demonstrates how to test the newly implemented advanced features.

## Prerequisites

```bash
cd c_version
make clean
make
```

## Feature Tests

### 1. HTTP Header Injection Test

Create a test configuration:

```bash
cat > config_http_test.json << 'EOF'
{
  "log_level": "debug",
  "crypto_key": "test_encryption_key",
  "rules": [
    {
      "name": "http-injector",
      "listen": "0.0.0.0:8080",
      "enable_regexp": true,
      "first_packet_timeout": 5000,
      "http_disguise": {
        "enabled": true,
        "headers": {
          "X-Forwarded-For": "203.0.113.1",
          "X-Custom-Header": "TestValue"
        }
      },
      "traffic_log": {
        "enabled": true,
        "log_file": "traffic_http_test.log",
        "log_content": true,
        "max_content_bytes": 2048
      },
      "targets": [
        {
          "address": "httpbin.org:80",
          "regexp": "^GET"
        }
      ]
    }
  ]
}
EOF
```

Start the proxy:
```bash
./switcher --config config_http_test.json &
PROXY_PID=$!
```

Test with curl:
```bash
# This should inject the custom headers
curl -v http://localhost:8080/headers

# Check the traffic log
cat traffic_http_test.log

# Stop the proxy
kill $PROXY_PID
```

Expected: The injected headers (X-Forwarded-For, X-Custom-Header) should appear in the response from httpbin.org/headers.

---

### 2. Conditional Routing (Time-Based) Test

```bash
cat > config_routing_test.json << 'EOF'
{
  "log_level": "debug",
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
      "traffic_log": {
        "enabled": true,
        "log_file": "traffic_routing_test.log"
      },
      "targets": [
        {
          "address": "127.0.0.1:9999"
        }
      ]
    }
  ]
}
EOF
```

Setup test servers:
```bash
# Terminal 1: Start backend server 1
nc -l 9001 &
PID1=$!

# Terminal 2: Start backend server 2
nc -l 9002 &
PID2=$!

# Start the proxy
./switcher --config config_routing_test.json &
PROXY_PID=$!

# Test connection
echo "test" | nc localhost 9000

# Check which backend received the connection based on current time
cat traffic_routing_test.log

# Cleanup
kill $PID1 $PID2 $PROXY_PID
```

---

### 3. IP-Based Routing Test

```bash
cat > config_ip_routing_test.json << 'EOF'
{
  "log_level": "debug",
  "rules": [
    {
      "name": "ip-router",
      "listen": "0.0.0.0:9000",
      "routing": {
        "enabled": true,
        "conditions": [
          {
            "target": "127.0.0.1:9001",
            "ip_ranges": [
              {"start": "127.0.0.1", "end": "127.0.0.255"}
            ]
          },
          {
            "target": "127.0.0.1:9002",
            "ip_ranges": [
              {"start": "192.168.0.1", "end": "192.168.255.255"}
            ]
          }
        ]
      },
      "targets": [
        {
          "address": "127.0.0.1:9999"
        }
      ]
    }
  ]
}
EOF
```

Test (connections from 127.0.0.1 should route to 9001):
```bash
nc -l 9001 &
./switcher --config config_ip_routing_test.json &
echo "test" | nc localhost 9000
```

---

### 4. Traffic Logging Test

```bash
cat > config_logging_test.json << 'EOF'
{
  "log_level": "info",
  "rules": [
    {
      "name": "logging-test",
      "listen": "0.0.0.0:8000",
      "traffic_log": {
        "enabled": true,
        "log_file": "detailed_traffic.log",
        "log_content": true,
        "max_content_bytes": 1024
      },
      "targets": [
        {
          "address": "127.0.0.1:8001"
        }
      ]
    }
  ]
}
EOF
```

Test:
```bash
# Start backend
echo "HTTP/1.1 200 OK\r\n\r\nHello World" | nc -l 8001 &
BACKEND_PID=$!

# Start proxy
./switcher --config config_logging_test.json &
PROXY_PID=$!

sleep 1

# Send request
echo "GET / HTTP/1.1\r\nHost: localhost\r\n\r\n" | nc localhost 8000

# Check logs
cat detailed_traffic.log

# Should show:
# - SESSION_START with client IP and target
# - DATA entries with direction (sent/received)
# - Packet content (if log_content: true)
# - SESSION_END with statistics

# Cleanup
kill $BACKEND_PID $PROXY_PID
```

---

### 5. Encryption Test

```bash
cat > test_crypto.c << 'EOF'
#include "crypto.h"
#include <stdio.h>
#include <string.h>

int main() {
    // Initialize
    crypto_init("my_secret_key");
    
    // Test encryption
    const char *plaintext = "sensitive_password_123";
    printf("Original: %s\n", plaintext);
    
    char *encrypted = crypto_encrypt_string(plaintext);
    if (encrypted) {
        printf("Encrypted: %s\n", encrypted);
        
        char *decrypted = crypto_decrypt_string(encrypted);
        if (decrypted) {
            printf("Decrypted: %s\n", decrypted);
            
            if (strcmp(plaintext, decrypted) == 0) {
                printf("✓ Encryption/Decryption successful!\n");
            } else {
                printf("✗ Decryption failed!\n");
            }
            free(decrypted);
        }
        free(encrypted);
    }
    
    // Cleanup
    crypto_cleanup();
    return 0;
}
EOF

gcc -o test_crypto test_crypto.c crypto.c logger.c -lssl -lcrypto -pthread
./test_crypto
```

---

### 6. Combined Features Test

Test all features together:

```bash
cat > config_full_test.json << 'EOF'
{
  "log_level": "debug",
  "crypto_key": "production_key_2024",
  "rules": [
    {
      "name": "advanced-proxy",
      "listen": "0.0.0.0:8080",
      "enable_regexp": true,
      "first_packet_timeout": 5000,
      "http_disguise": {
        "enabled": true,
        "headers": {
          "X-Forwarded-For": "10.0.0.1",
          "Via": "1.1 advanced-proxy"
        }
      },
      "routing": {
        "enabled": true,
        "conditions": [
          {
            "target": "backend1.local:80",
            "time_ranges": [
              {"start": "09:00", "end": "17:00"}
            ],
            "ip_ranges": [
              {"start": "192.168.1.1", "end": "192.168.1.100"}
            ]
          }
        ]
      },
      "traffic_log": {
        "enabled": true,
        "log_file": "production_traffic.log",
        "log_content": false
      },
      "targets": [
        {
          "address": "127.0.0.1:8081",
          "regexp": "GET"
        }
      ],
      "blacklist": {
        "10.0.0.99": true
      }
    }
  ]
}
EOF
```

---

## Verification Commands

### Check if program compiled with all features:
```bash
nm switcher | grep -E "crypto|http_disguise|routing|traffic_log"
```

### Check for required libraries:
```bash
ldd switcher
```

Should show:
- libssl.so
- libcrypto.so
- libcjson.so
- libpthread.so

### Test memory leaks (optional):
```bash
valgrind --leak-check=full ./switcher --config config_test.json
```

---

## Performance Testing

### Benchmark throughput:
```bash
# Start proxy
./switcher --config config_test.json &
PROXY_PID=$!

# Start backend
nc -l 8081 > /dev/null &
BACKEND_PID=$!

# Test with iperf or similar
# For simple test:
time dd if=/dev/zero bs=1M count=100 | nc localhost 8080 > /dev/null

# Cleanup
kill $PROXY_PID $BACKEND_PID
```

---

## Troubleshooting

### Debug Mode
Always use `"log_level": "debug"` when testing to see detailed information.

### Common Issues

1. **Headers not injected**: Ensure `enable_regexp: true` is set
2. **Routing not working**: Check system time and IP ranges
3. **Compilation errors**: Ensure all dependencies are installed
4. **Runtime crashes**: Check for null pointers in logs

### Enable Core Dumps
```bash
ulimit -c unlimited
./switcher --config config.json
# If it crashes:
gdb ./switcher core
```

---

## Clean Up

```bash
# Stop all background processes
killall switcher nc

# Remove test logs
rm -f *.log

# Remove test configs
rm -f config_*_test.json
```
