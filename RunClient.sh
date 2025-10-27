#!/bin/bash

# Stop on any error
set -e

# Create build directory if it doesn't exist
mkdir -p build
cd build

# Run cmake and build
cmake ..
make -j8 client

# Run the program
echo "Running client..."
./client
