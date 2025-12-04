#!/bin/bash

# Simple script to build and run tests
# Usage: ./run_tests.sh

set -e

echo "=========================================="
echo "Building and Running Rummikub Tests"
echo "=========================================="

# Create build directory if it doesn't exist
if [ ! -d "build" ]; then
    echo "Creating build directory..."
    mkdir build
fi

cd build

# Configure if needed
if [ ! -f "CMakeCache.txt" ]; then
    echo ""
    echo "Configuring CMake..."
    cmake ..
fi

# Build tests
echo ""
echo "Building tests..."
make rummikub_tests_exec -j$(nproc 2>/dev/null || sysctl -n hw.ncpu 2>/dev/null || echo 4)

# Run tests
echo ""
echo "=========================================="
echo "Running Tests"
echo "=========================================="
./rummikub_tests_exec

echo ""
echo "=========================================="
echo "All tests completed!"
echo "=========================================="
