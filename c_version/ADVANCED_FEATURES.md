# Advanced Features for C Version

This document describes the advanced features added to the C version of the Switcher port forwarding tool.

## Features Overview

1. **HTTP Header Injection (Protocol Disguise)**
2. **TLS Certificate Forgery (Protocol Disguise)**
3. **Conditional Routing (Time and IP-based)**
4. **Memory Security (Sensitive Data Encryption)**
5. **Traffic Logging**

---

## 1. HTTP Header Injection

### Description
Injects custom HTTP headers into HTTP requests passing through the proxy. This can be used to add forwarding headers, modify user agents, or add custom headers for protocol disguise.

### Configuration
```json
{
  "http_disguise": {
    "enabled": true,
    "headers": {
      "X-Forwarded-For": "203.0.113.1",
      "X-Real-IP": "203.0.113.1",
      "User-Agent": "Mozilla/5.0 (Windows NT 10.0; Win64; x64)",
      "X-Custom-Header": "CustomValue"
    }
  }
}
```

### Features
- Automatically detects HTTP requests (GET, POST, PUT, DELETE, etc.)
- Injects headers before the end of the HTTP header section
- Preserves request body and other headers
- Only works with `enable_regexp: true` mode

### Implementation Files
- `protocol_http.h` / `protocol_http.c`

---

## 2. TLS Certificate Forgery

### Description
Generates self-signed TLS certificates on-the-fly to perform TLS handshakes with clients. This allows the proxy to terminate TLS connections and inspect/modify traffic before forwarding.

### Configuration
```json
{
  "tls_disguise": {
    "enabled": true,
    "common_name": "www.google.com"
  }
}
```

### Features
- Generates RSA 2048-bit self-signed certificates
- Customizable Common Name (CN) field
- Uses OpenSSL for certificate generation and TLS handling
- Automatically detects TLS Client Hello messages

### Implementation Files
- `protocol_tls.h` / `protocol_tls.c`

### Notes
- Client must trust the self-signed certificate or ignore certificate validation
- Primarily for testing and specific use cases

---

## 3. Conditional Routing

### Description
Routes connections to different targets based on time of day and client IP address ranges.

### Configuration
```json
{
  "routing": {
    "enabled": true,
    "conditions": [
      {
        "target": "192.168.1.100:80",
        "time_ranges": [
          {"start": "09:00", "end": "17:00"}
        ],
        "ip_ranges": [
          {"start": "192.168.1.1", "end": "192.168.1.255"}
        ]
      },
      {
        "target": "192.168.2.100:80",
        "time_ranges": [
          {"start": "18:00", "end": "23:59"}
        ]
      }
    ]
  }
}
```

### Features

#### Time-based Routing
- Route based on hour and minute (HH:MM format)
- Supports time ranges that span midnight (e.g., 23:00 to 02:00)
- Uses local system time

#### IP-based Routing
- Route based on client IP address ranges
- Supports IPv4 CIDR-like ranges with start and end IPs
- Multiple IP ranges per condition

#### Condition Matching
- Both time and IP conditions must match (AND logic)
- If a condition has no time ranges, time is ignored
- If a condition has no IP ranges, IP is ignored
- First matching condition wins

### Implementation Files
- `routing.h` / `routing.c`

---

## 4. Sensitive Data Encryption

### Description
Encrypts sensitive configuration data in memory using AES-256-CBC encryption. This prevents sensitive information like passwords and keys from being stored in plaintext in memory.

### Configuration
```json
{
  "crypto_key": "my_secure_encryption_key_2024"
}
```

### Features
- AES-256-CBC encryption
- Master key derived from configuration using SHA-256
- Secure memory zeroing when freeing encrypted data
- Random IV generation for each encryption operation
- Hex-encoded ciphertext for storage

### Implementation Files
- `crypto.h` / `crypto.c`

### API Usage
```c
// Initialize crypto module
crypto_init("master_key");

// Encrypt a string
char *encrypted = crypto_encrypt_string("sensitive_data");

// Decrypt a string
char *decrypted = crypto_decrypt_string(encrypted);

// Secure zero memory
crypto_secure_zero(buffer, buffer_size);

// Cleanup
crypto_cleanup();
```

---

## 5. Traffic Logging

### Description
Comprehensive traffic logging system that records connection sessions, data transfer statistics, and optionally packet content.

### Configuration
```json
{
  "traffic_log": {
    "enabled": true,
    "log_file": "traffic.log",
    "log_content": true,
    "max_content_bytes": 512
  }
}
```

### Features

#### Session Logging
- Records connection start and end times
- Logs client IP and target address
- Tracks session duration
- Records bytes sent and received

#### Content Logging
- Optional packet content logging
- Configurable maximum content bytes per log entry
- Displays printable characters and hex for non-printable
- Direction-aware (sent vs received)

#### Thread Safety
- Mutex-protected file writes
- Safe for concurrent connections

### Log Format
```
[2024-01-15 10:30:45] SESSION_START client=192.168.1.100 target=10.0.0.1:80
[2024-01-15 10:30:45] DATA client=192.168.1.100 direction=sent bytes=512
  Content: GET / HTTP/1.1\r\nHost: example.com...
[2024-01-15 10:30:46] DATA client=192.168.1.100 direction=received bytes=1024
[2024-01-15 10:30:50] SESSION_END client=192.168.1.100 target=10.0.0.1:80 duration=5s sent=512 received=1024
```

### Implementation Files
- `traffic_log.h` / `traffic_log.c`

---

## Building with Advanced Features

### Prerequisites
```bash
# Install required libraries
sudo apt-get install libcjson-dev libssl-dev

# Or on other systems:
# CentOS/RHEL: sudo yum install cjson-devel openssl-devel
# macOS: brew install cjson openssl
```

### Compilation
```bash
cd c_version
make clean
make
```

### Running
```bash
# Use the advanced configuration
./switcher --config config_advanced.json

# Or with custom config
./switcher -c /path/to/config.json
```

---

## Security Considerations

### HTTP Header Injection
- Use responsibly and only for legitimate purposes
- Can be detected by target servers through header analysis
- May violate terms of service of some services

### TLS Certificate Forgery
- Self-signed certificates will trigger browser warnings
- Should not be used for man-in-the-middle attacks on production traffic
- Legal implications vary by jurisdiction

### Encryption
- The crypto key should be kept secret
- Consider using environment variables instead of config file
- Encryption protects memory but not the config file itself

### Traffic Logging
- Log files can contain sensitive information
- Ensure proper file permissions (e.g., chmod 600)
- Regularly rotate and securely delete old logs
- Be aware of privacy and compliance requirements (GDPR, etc.)

---

## Performance Impact

| Feature | Performance Impact | Notes |
|---------|-------------------|-------|
| HTTP Header Injection | Low | Only affects HTTP traffic |
| TLS Certificate Forgery | Medium | TLS handshake overhead |
| Conditional Routing | Very Low | Simple time/IP checks |
| Encryption | Low | Only used for config data |
| Traffic Logging | Low-Medium | Depends on log_content setting |

---

## Troubleshooting

### HTTP Headers Not Injected
- Ensure `enable_regexp: true` is set
- Check that traffic is actually HTTP
- Verify buffer size is sufficient
- Check debug logs for injection messages

### TLS Handshake Failures
- Verify OpenSSL is properly installed
- Check certificate generation logs
- Ensure client supports TLS protocol version
- Try with `openssl s_client` for testing

### Routing Not Working
- Verify system time is correct
- Check time format (HH:MM)
- Verify IP address formats
- Enable debug logging to see match results

### Compilation Errors
- Ensure all dependencies are installed
- Check OpenSSL version (requires 1.1.0+)
- Verify cJSON library is installed
- Check compiler flags in Makefile

---

## Example Use Cases

### Load Balancing by Time
Route traffic to different servers based on time of day:
- Business hours → production server
- Off-hours → backup server

### Development/Testing
- Inject custom headers for testing backend behavior
- Log all traffic for debugging
- Route specific IPs to development environment

### Security Testing
- Test application behavior with modified headers
- Verify proper TLS certificate validation
- Analyze traffic patterns and data flows

---

## API Reference

### HTTP Disguise
```c
http_disguise_config_t *http_disguise_create(void);
void http_disguise_add_header(http_disguise_config_t *config, const char *key, const char *value);
bool http_disguise_inject(http_disguise_config_t *config, char *buffer, size_t buffer_size, size_t *data_len);
void http_disguise_free(http_disguise_config_t *config);
```

### TLS Disguise
```c
tls_disguise_config_t *tls_disguise_create(const char *common_name);
bool tls_disguise_generate_cert(tls_disguise_config_t *config);
SSL *tls_disguise_wrap_socket(tls_disguise_config_t *config, int sockfd);
void tls_disguise_free(tls_disguise_config_t *config);
```

### Routing
```c
routing_config_t *routing_config_create(void);
routing_condition_t *routing_condition_create(const char *target_address);
void routing_condition_add_time_range(routing_condition_t *condition, int sh, int sm, int eh, int em);
void routing_condition_add_ip_range(routing_condition_t *condition, const char *ip_start, const char *ip_end);
const char *routing_config_match(routing_config_t *config, const char *client_ip, time_t current_time);
void routing_config_free(routing_config_t *config);
```

### Traffic Logging
```c
traffic_log_config_t *traffic_log_create(const char *log_file);
traffic_session_t *traffic_session_create(const char *client_ip, const char *target_address);
void traffic_log_session_start(traffic_log_config_t *config, traffic_session_t *session);
void traffic_log_session_end(traffic_log_config_t *config, traffic_session_t *session);
void traffic_log_data(traffic_log_config_t *config, traffic_session_t *session, 
                     const char *direction, const void *data, size_t len);
void traffic_log_free(traffic_log_config_t *config);
```

### Cryptography
```c
void crypto_init(const char *master_key);
char *crypto_encrypt_string(const char *plaintext);
char *crypto_decrypt_string(const char *ciphertext);
void crypto_secure_zero(void *ptr, size_t len);
void crypto_cleanup(void);
```

---

## License

Same as the main project.

## Contributing

When contributing to these advanced features:
1. Maintain backward compatibility
2. Add appropriate error handling
3. Update documentation
4. Add unit tests where applicable
5. Follow the existing code style

## Support

For issues or questions about these features, please open an issue on the project repository.
