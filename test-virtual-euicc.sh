#!/bin/bash
# Test script for v-euicc virtual eUICC integration with lpac

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
V_EUICC_DIR="$SCRIPT_DIR/v-euicc"
LPAC_DIR="$SCRIPT_DIR/lpac"

echo "=========================================="
echo "v-euicc Virtual eUICC Integration Test"
echo "=========================================="
echo

# Check if builds exist
if [ ! -f "$V_EUICC_DIR/build/v-euicc-daemon" ]; then
    echo "ERROR: v-euicc daemon not built"
    echo "Run: cd v-euicc && mkdir build && cd build && cmake .. && make"
    exit 1
fi

if [ ! -f "$LPAC_DIR/build/driver/driver_apdu_virtcard.so" ]; then
    echo "ERROR: virtcard driver not built"
    echo "Run: cd lpac/build && make driver_apdu_virtcard"
    exit 1
fi

if [ ! -f "$LPAC_DIR/build/src/lpac" ]; then
    echo "ERROR: lpac not built"
    echo "Run: cd lpac && mkdir build && cd build && cmake .. && make"
    exit 1
fi

echo "✓ All binaries found"
echo

# Kill any existing daemon
pkill -9 v-euicc-daemon 2>/dev/null || true
sleep 1

# Start daemon
echo "Starting v-euicc daemon..."
$V_EUICC_DIR/build/v-euicc-daemon --verbose > /tmp/v-euicc.log 2>&1 &
DAEMON_PID=$!
sleep 2

# Check if daemon is running
if ! kill -0 $DAEMON_PID 2>/dev/null; then
    echo "ERROR: Daemon failed to start"
    cat /tmp/v-euicc.log
    exit 1
fi

echo "✓ Daemon running (PID: $DAEMON_PID)"
echo

# Check socket
if [ ! -S /tmp/v-euicc.sock ]; then
    echo "ERROR: Socket not created"
    kill $DAEMON_PID
    exit 1
fi

echo "✓ Socket created: /tmp/v-euicc.sock"
echo

# Export environment
export LPAC_APDU=virtcard
export PATH="$LPAC_DIR/build/src:$PATH"

# Test 1: Driver list
echo "Test 1: List drivers"
echo "Command: lpac driver list"
$LPAC_DIR/build/src/lpac driver list | grep -q virtcard
if [ $? -eq 0 ]; then
    echo "✓ virtcard driver detected"
else
    echo "✗ virtcard driver not found"
    kill $DAEMON_PID
    exit 1
fi
echo

# Test 2: Chip info (GetEID)
echo "Test 2: Get chip info (EID)"
echo "Command: lpac chip info"
OUTPUT=$($LPAC_DIR/build/src/lpac chip info 2>&1)
echo "$OUTPUT" | grep -q '"code":0'
if [ $? -eq 0 ]; then
    EID=$(echo "$OUTPUT" | grep -o '"eidValue":"[^"]*"' | cut -d'"' -f4)
    echo "✓ EID retrieved: $EID"
else
    echo "✗ Failed to get EID"
    echo "$OUTPUT"
    kill $DAEMON_PID
    exit 1
fi
echo

# Test 3: Multiple commands
echo "Test 3: Multiple commands in sequence"
for i in {1..3}; do
    echo "  Command $i..."
    $LPAC_DIR/build/src/lpac chip info > /dev/null 2>&1
    if [ $? -eq 0 ]; then
        echo "  ✓ Command $i succeeded"
    else
        echo "  ✗ Command $i failed"
        kill $DAEMON_PID
        exit 1
    fi
done
echo

# Cleanup
echo "Stopping daemon..."
kill $DAEMON_PID 2>/dev/null
wait $DAEMON_PID 2>/dev/null || true
rm -f /tmp/v-euicc.sock
echo "✓ Cleanup complete"
echo

echo "=========================================="
echo "All tests passed! ✓"
echo "=========================================="
echo
echo "To use manually:"
echo "  1. Start daemon: cd v-euicc/build && ./v-euicc-daemon --verbose"
echo "  2. In another terminal: export LPAC_APDU=virtcard"
echo "  3. Run lpac: cd lpac/build && ./src/lpac chip info"



