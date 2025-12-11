#!/bin/bash

# Convenience launcher for local testing of the lobby prototype

set -e

if [ ! -f "CMakeLists.txt" ]; then
    echo "Error: Run this script from the project root directory"
    exit 1
fi

if [ ! -f "build/Server" ] || [ ! -f "build/Client" ]; then
    echo "Error: executables not found. Build the project first:"
    echo "  cmake -S . -B build && cmake --build build"
    exit 1
fi

cleanup() {
    echo "Shutting down..."
    for pid in $CLIENT3_PID $CLIENT2_PID $CLIENT1_PID $SERVER_PID; do
        [ -n "$pid" ] || continue
        kill "$pid" 2>/dev/null || true
    done
    # Give processes a moment to exit cleanly, then force-kill any stragglers
    sleep 1
    for pid in $CLIENT3_PID $CLIENT2_PID $CLIENT1_PID $SERVER_PID; do
        [ -n "$pid" ] || continue
        if kill -0 "$pid" 2>/dev/null; then
            kill -9 "$pid" 2>/dev/null || true
        fi
        wait "$pid" 2>/dev/null || true
    done
    echo "Shutdown complete"
}

trap cleanup EXIT INT TERM

cd build

echo "Starting server on 127.0.0.1:12345..."
./Server 127.0.0.1 12345 &
SERVER_PID=$!

sleep 1

echo "Starting Client 1..."
./Client --gui-testing&
CLIENT1_PID=$!

sleep .5

echo "Starting Client 2..."
./Client --gui-testing&
CLIENT2_PID=$!

sleep .5

echo "Starting Client 3..."
./Client --gui-testing&
CLIENT3_PID=$!


echo "All components started. Close any window or press Ctrl+C to stop."

wait
