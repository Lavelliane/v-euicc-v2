# Virtual eUICC Integration with lpac

## Overview

This document describes the integration between lpac and the v-euicc virtual eUICC daemon.

## Architecture

```
┌─────────────────┐         Unix Socket          ┌──────────────────┐
│                 │    /tmp/v-euicc.sock          │                  │
│      lpac       │ ◄─────────────────────────► │  v-euicc daemon  │
│                 │   Binary Protocol            │                  │
│  (virtcard.c)   │   [4-byte len][APDU]         │  (apdu_handler)  │
└─────────────────┘                              └──────────────────┘
```

## Components

### lpac Side

**File**: `lpac/driver/apdu/virtcard.c`

The virtcard APDU driver implements the `euicc_apdu_interface`:
- `connect()` - Connects to Unix domain socket
- `disconnect()` - Closes socket
- `logic_channel_open()` - Opens logical channel
- `logic_channel_close()` - Closes logical channel
- `transmit()` - Sends APDU and receives response

### v-euicc Side

**Directory**: `v-euicc/`

The standalone daemon implements:
- Socket server listening on `/tmp/v-euicc.sock`
- Wire protocol handler (length-prefixed frames)
- APDU command processor
- Virtual eUICC state management

## Wire Protocol

### Frame Format
```
┌────────────────┬──────────────────┐
│  Length (4B)   │   APDU Data      │
│  (network order)│   (variable)     │
└────────────────┴──────────────────┘
```

- **Length**: 4 bytes, network byte order (big-endian)
- **Data**: APDU bytes (up to 4096 bytes)

### Example Exchange

1. **lpac sends GetEID command**:
   ```
   Length: 0x00000006
   APDU:   81 E2 91 00 06 BF3E035C015A
   ```

2. **v-euicc responds with EID**:
   ```
   Length: 0x00000014
   APDU:   BF3E125A1089044930001012345678901234567890 9000
   ```

## Configuration

### Environment Variables

**lpac**:
- `LPAC_APDU=virtcard` - Select virtcard driver
- `LPAC_APDU_VIRTCARD_SOCKET=/path/to/socket` - Custom socket path

**v-euicc**:
- `V_EUICC_SOCKET=/path/to/socket` - Socket path (or use --socket flag)

## Usage Example

### Terminal 1: Start Daemon
```bash
cd v-euicc/build
./v-euicc-daemon --verbose
```

Output:
```
[2025-10-16 16:05:00] [INFO ] v-euicc virtual eUICC daemon starting...
[2025-10-16 16:05:00] [INFO ] Socket path: /tmp/v-euicc.sock
[2025-10-16 16:05:00] [INFO ] eUICC state initialized
[2025-10-16 16:05:00] [INFO ] Added 2 test profiles
[2025-10-16 16:05:00] [INFO ] Server listening on /tmp/v-euicc.sock
[2025-10-16 16:05:00] [INFO ] Waiting for client connection...
```

### Terminal 2: Use lpac
```bash
cd lpac/build
export LPAC_APDU=virtcard
./src/lpac chip info
```

Output:
```
virtcard: Connected to /tmp/v-euicc.sock
{"type":"lpa","payload":{"code":0,"message":"success","data":{"eidValue":"89044930001012345678901234567890"}}}
virtcard: Disconnected
```

## Building

### Build v-euicc
```bash
cd v-euicc
mkdir build && cd build
cmake ..
make
```

### Build lpac with virtcard
```bash
cd lpac
mkdir build && cd build
cmake ..
make driver_apdu_virtcard
```

The virtcard driver will be built as `driver_apdu_virtcard.so` and installed to the driver directory.

## Testing

### Sanity Checks

1. **Daemon starts and creates socket**:
   ```bash
   ./v-euicc-daemon --verbose &
   ls -la /tmp/v-euicc.sock
   ```

2. **lpac can list drivers**:
   ```bash
   export LPAC_APDU=virtcard
   lpac driver list
   # Should show virtcard in LPAC_APDU array
   ```

3. **lpac can retrieve EID**:
   ```bash
   export LPAC_APDU=virtcard
   lpac chip info
   # Should return EID: 89044930001012345678901234567890
   ```

4. **lpac can connect/disconnect**:
   ```bash
   export LPAC_APDU=virtcard
   lpac chip info
   lpac chip info
   # Multiple commands should work
   ```

## Current Status

### Working ✓
- Socket communication (Unix domain socket)
- Wire protocol (binary length-prefixed)
- APDU exchange (send/receive)
- GetEID command
- Channel management (open/close)
- Multiple lpac commands in sequence

### Limitations
- Single client only (daemon handles one connection at a time)
- Limited ES10c command support
- No persistent storage
- Profile operations not fully implemented

## Future Enhancements

1. **Full GSMA RSP Support**
   - Complete ES10a/ES10b/ES10c implementation
   - Profile download via SM-DP+
   - Notification handling

2. **Multiple Clients**
   - Connection pooling
   - Concurrent request handling

3. **Persistence**
   - Save profiles to disk
   - Configuration file support

4. **Security**
   - Socket permissions
   - Client authentication
   - TLS support (optional)

5. **Systemd Integration**
   - Service file
   - Auto-start on boot
   - Socket activation


