# Gopher Protocol Testing Guide

## Overview

FlipperHTTP now supports the Gopher protocol (RFC 1436) for browsing Gopherspace. This document describes how to test the Gopher functionality.

## Build Instructions

### Option 1: Arduino IDE

1. Open `src/flipper-http.ino` in Arduino IDE
2. Select board: **ESP32S2 Dev Module** (for WiFi Developer Board)
3. Configure settings:
   - Upload Speed: 921600
   - Flash Mode: QIO
   - Flash Size: 4MB
   - Partition Scheme: Default 4MB with spiffs
4. Click **Upload**

### Option 2: PlatformIO (Advanced)

```bash
cd src
pio run -e esp32s2 --target upload
```

## Serial Monitor Testing

### 1. Basic Connection Test

```
Command: [PING]
Expected: [PONG]
```

### 2. WiFi Connection

```
Command: [WIFI/CONNECT]
Expected: [SUCCESS] Connected to Wifi.
```

### 3. Simple Gopher Request (Root Directory)

```
Command: [GOPHER:gopher.floodgap.com:70:]
Expected:
[GOPHER/CONNECTING]
[GOPHER/CONNECTED]
[GOPHER/RECEIVING]
1About Gopher	/gopher	gopher.floodgap.com	70
1News	/gopher/news	gopher.floodgap.com	70
...
[GOPHER/END]
```

### 4. Gopher Request with Selector

```
Command: [GOPHER:gopher.floodgap.com:70:/gopher]
Expected: Menu items from the /gopher directory
```

### 5. JSON Format Request

```json
Command: [GOPHER]{"host":"gopher.floodgap.com","port":70,"selector":"/"}
Expected: Same as simple format
```

### 6. Text File Request

```
Command: [GOPHER:gopher.floodgap.com:70:/gopher/welcome.txt]
Expected: Plain text content
```

## Response Format

### Status Messages

| Message | Meaning |
|---------|---------|
| `[GOPHER/CONNECTING]` | Attempting TCP connection to server |
| `[GOPHER/CONNECTED]` | Connected successfully |
| `[GOPHER/RECEIVING]` | Receiving data from server |
| `[GOPHER/END]` | Transfer complete |
| `[ERROR] ...` | Error occurred |

### Gopher Menu Format

Each menu line follows the RFC 1436 format:
```
<type><display_text>\t<selector>\t<host>\t<port>
```

Example:
```
1Welcome to Gopher	/welcome	gopher.example.com	70
0About this server	/about.txt	gopher.example.com	70
iThis is information		fake	0
```

## Test Servers

Use these public Gopher servers for testing:

1. **Floodgap Systems** (Main test server)
   - Host: `gopher.floodgap.com`
   - Port: `70`
   - Selector: `` (empty for root)

2. **Gopherpedia** (Wikipedia)
   - Host: `gopherpedia.com`
   - Port: `70`
   - Selector: ``

3. **Project Gutenberg**
   - Host: `dante.pglaf.org`
   - Port: `70`
   - Selector: `/`

4. **Bitreich**
   - Host: `bitreich.org`
   - Port: `70`
   - Selector: ``

5. **The Gopher Project**
   - Host: `gopher.quux.org`
   - Port: `70`
   - Selector: ``

## Command Format Details

### Simple Format

```
[GOPHER:host:port:selector]
```

- **host**: Hostname or IP address (required)
- **port**: Port number (optional, default 70)
- **selector**: Path/selector (optional, empty for root)

Examples:
```
[GOPHER:gopher.floodgap.com:70:]
[GOPHER:gopherpedia.com:70:/search]
[GOPHER:sdf.org]  (uses default port 70, root selector)
```

### JSON Format

```json
[GOPHER]{"host":"hostname","port":70,"selector":"/path"}
```

All fields are strings except `port` which is a number.

Examples:
```json
[GOPHER]{"host":"gopher.floodgap.com","port":70,"selector":""}
[GOPHER]{"host":"gopherpedia.com","port":70,"selector":"/search"}
```

## Error Conditions

### Connection Errors

```
[ERROR] Not connected to WiFi. Failed to reconnect.
[ERROR] Gopher connection failed: Failed to connect to server
[ERROR] Gopher host cannot be empty.
```

### Receive Errors

```
[ERROR] Gopher receive error: Connection timeout
[ERROR] No data received from Gopher server.
```

### Parse Errors

```
[ERROR] Failed to parse Gopher JSON.
[ERROR] JSON must contain 'host'.
```

## Testing Checklist

- [ ] Ping test successful
- [ ] WiFi connects
- [ ] Basic Gopher request to floodgap.com works
- [ ] Menu items display correctly
- [ ] Text file request works
- [ ] Different servers accessible (gopherpedia, gutenberg)
- [ ] Selector paths work correctly
- [ ] JSON format works
- [ ] Default port (70) works when omitted
- [ ] Error handling works (invalid host, timeout)
- [ ] Gopher terminator (".") detected correctly
- [ ] UART buffering works for large responses

## Known Limitations

1. **No Binary File Support**: Types 5, 6, 9 (binary files) return text data
2. **No Search Support**: Type 7 (search servers) not yet implemented
3. **10 Second Timeout**: Connections close after 10 seconds of no data
4. **512 Byte Line Buffer**: Lines longer than 512 bytes are truncated

## Debugging Tips

### Enable Verbose Logging

Add debug prints in `gopher_client.cpp`:
```cpp
Serial.print("DEBUG: Connecting to ");
Serial.println(host);
```

### Monitor with PuTTY/Screen

**Windows (PuTTY):**
- Serial line: COM port
- Speed: 115200
- Connection type: Serial

**Linux/Mac:**
```bash
screen /dev/ttyUSB0 115200
# or
minicom -D /dev/ttyUSB0 -b 115200
```

### Check WiFi Connection

```
[WIFI/STATUS]  → Should return "true"
[WIFI/SSID]    → Should return connected network name
[IP/ADDRESS]   → Should return local IP
```

## Next Steps

After successful ESP32 testing:

1. Test with Flipper Zero application
2. Verify UART communication end-to-end
3. Test navigation between menus
4. Test bookmark functionality
5. Performance testing with large responses

## Reporting Issues

If you encounter issues:

1. Note the exact command sent
2. Capture the full serial output
3. Test with multiple servers
4. Check WiFi connection status
5. Verify correct baud rate (115200)

## References

- RFC 1436: https://www.rfc-editor.org/rfc/rfc1436
- Gopher via HTTP: https://gopher.floodgap.com/gopher/
- FlipperHTTP API: https://www.jblanked.com/api/FlipperHTTP/
