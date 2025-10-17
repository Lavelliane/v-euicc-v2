# v-euicc - Virtual eUICC Daemon

A standalone virtual eUICC implementation that lpac can communicate with via Unix domain sockets.

## Overview

v-euicc implements a virtual eUICC that communicates with lpac over Unix domain sockets using a binary length-prefixed wire protocol. This enables testing and development of eSIM functionality without physical hardware.

## Features

- Unix domain socket communication
- Binary length-prefixed wire protocol (4-byte length, network byte order)
- Basic GSMA Consumer eSIM RSP support
- ES10c command handling (GetEID, GetProfilesInfo)
- Logical channel management
- In-memory profile storage (planned)

## Building

```bash
mkdir build && cd build
cmake ..
make
```

## Usage

### Starting the Daemon

```bash
# Start with default socket path (/tmp/v-euicc.sock)
./v-euicc-daemon --verbose

# Or specify custom socket path
./v-euicc-daemon --verbose --socket /tmp/custom-euicc.sock

# Or via environment variable
V_EUICC_SOCKET=/tmp/custom-euicc.sock ./v-euicc-daemon --verbose
```

### Using with lpac

In another terminal:

```bash
# Set lpac to use virtcard driver
export LPAC_APDU=virtcard

# Run lpac commands
lpac chip info
lpac profile list
```

### Custom Socket Path

If using a custom socket path, set it in lpac:

```bash
export LPAC_APDU=virtcard
export LPAC_APDU_VIRTCARD_SOCKET=/tmp/custom-euicc.sock
lpac chip info
```

## Architecture

### Components

- **main.c** - Daemon entry point, socket server, main event loop
- **protocol.c/h** - Wire protocol (length-prefixed frames)
- **logger.c/h** - Logging utilities
- **euicc_state.c/h** - Virtual eUICC state management
- **apdu_handler.c/h** - APDU command processing

### Wire Protocol

```
[4-byte length (network order)][APDU data]
```

Each APDU is prefixed with a 4-byte length field in network byte order (big-endian).

### Supported Commands

Currently implemented ES10c commands:
- GetEID (BF3E) - Returns virtual EID
- GetProfilesInfo (BF2D) - Returns profile list (stub)

Standard APDU commands:
- SELECT (A4)
- MANAGE CHANNEL (70)
- GET DATA (E2)
- STORE DATA (81)

## Development Status

### Completed ✓
- Unix domain socket server
- Binary wire protocol
- Basic APDU parsing and handling
- ES10c GetEID implementation
- Logical channel management
- Profile storage structure

### Planned
- Full profile management (enable/disable/delete)
- Profile download support
- Persistent storage
- Complete ES10c/ES10a/ES10b command set
- Multiple client support
- Authentication and security

## Testing

The daemon includes test profiles for development:
- Test Profile 1 (enabled)
- Test Profile 2 (disabled)

## License

Part of the v-eSIM project.



