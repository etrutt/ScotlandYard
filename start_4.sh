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
    [ -n "$CLIENT4_PID" ] && kill "$CLIENT4_PID" 2>/dev/null || true
    [ -n "$CLIENT3_PID" ] && kill "$CLIENT3_PID" 2>/dev/null || true
    [ -n "$CLIENT2_PID" ] && kill "$CLIENT2_PID" 2>/dev/null || true
    [ -n "$CLIENT1_PID" ] && kill "$CLIENT1_PID" 2>/dev/null || true
    [ -n "$SERVER_PID" ] && kill "$SERVER_PID" 2>/dev/null || true
    [ -n "$CLIENT4_PID" ] && wait "$CLIENT4_PID" 2>/dev/null || true
    [ -n "$CLIENT3_PID" ] && wait "$CLIENT3_PID" 2>/dev/null || true
    [ -n "$CLIENT2_PID" ] && wait "$CLIENT2_PID" 2>/dev/null || true
    [ -n "$CLIENT1_PID" ] && wait "$CLIENT1_PID" 2>/dev/null || true
    [ -n "$SERVER_PID" ] && wait "$SERVER_PID" 2>/dev/null || true
    echo "Shutdown complete"
}

trap cleanup EXIT INT TERM

cd build

echo "Starting server on 127.0.0.1:12345..."
./Server 127.0.0.1 12345 &
SERVER_PID=$!

sleep 1

echo "Starting Client 1..."
./Client &
CLIENT1_PID=$!

echo "Starting Client 2..."
./Client &
CLIENT2_PID=$!

echo "Starting Client 3..."
./Client &
CLIENT3_PID=$!

echo "Starting Client 4..."
./Client &
CLIENT4_PID=$!

echo "All components started. Close any window or press Ctrl+C to stop."

wait
