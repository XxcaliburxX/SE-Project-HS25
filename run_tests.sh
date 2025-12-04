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
./rummikub_tests_exec | tee test_results.txt

# Calculate test statistics
echo ""
echo "=========================================="
echo "Test Statistics"
echo "=========================================="

awk '
/^\[==========\] Running [0-9]+ tests/ { 
    match($0, /Running ([0-9]+) tests/, arr)
    total = arr[1]
}
/^\[  PASSED  \] ([0-9]+) tests/ { 
    match($0, /PASSED  \] ([0-9]+)/, arr)
    passed = arr[1]
}
/^\[  FAILED  \] ([0-9]+) tests/ { 
    match($0, /FAILED  \] ([0-9]+)/, arr)
    failed = arr[1]
}
END {
    if (total > 0) {
        if (failed == "") failed = 0
        if (passed == "") passed = total
        percentage = (passed / total) * 100
        printf "Total Tests:  %d\n", total
        printf "Passed:       %d\n", passed
        printf "Failed:       %d\n", failed
        printf "Success Rate: %.2f%%\n", percentage
        
        if (percentage == 100) {
            printf "\n✓ All tests passed!\n"
        } else {
            printf "\n✗ Some tests failed.\n"
        }
    }
}' test_results.txt

echo "=========================================="
