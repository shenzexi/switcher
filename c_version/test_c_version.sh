#!/bin/bash

echo "Testing C version of Switcher..."
echo

# Test 1: Check if compilation works
echo "Test 1: Compilation"
make clean > /dev/null 2>&1
if make > /dev/null 2>&1; then
    echo "✓ Compilation successful"
else
    echo "✗ Compilation failed"
    exit 1
fi

# Test 2: Check if binary exists
echo "Test 2: Binary exists"
if [ -f "./switcher" ]; then
    echo "✓ Binary created"
else
    echo "✗ Binary not found"
    exit 1
fi

# Test 3: Check if config loads
echo "Test 3: Config loading"
timeout 2s ./switcher -c config.json > /dev/null 2>&1 &
PID=$!
sleep 1
if kill -0 $PID 2>/dev/null; then
    echo "✓ Program started with config"
    kill $PID 2>/dev/null
    wait $PID 2>/dev/null
else
    echo "✗ Program failed to start"
    exit 1
fi

echo
echo "All tests passed!"
