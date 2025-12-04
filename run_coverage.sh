#!/bin/bash

# Script to build tests with coverage instrumentation and generate coverage report
# Usage: ./run_coverage.sh

set -e

echo "=========================================="
echo "Rummikub Test Coverage Report Generator"
echo "=========================================="

# Check if lcov is installed
if ! command -v lcov &> /dev/null; then
    echo "Error: lcov is not installed. Install it with:"
    echo "  Ubuntu/Debian: sudo apt-get install lcov"
    echo "  MacOS: brew install lcov"
    exit 1
fi

# Check if gcov/g++ is available
if ! command -v gcov &> /dev/null; then
    echo "Error: gcov is not installed. Install build-essential/gcc."
    exit 1
fi

# Clean previous build and coverage data
echo ""
echo "Step 1: Cleaning previous build..."
rm -rf build_coverage
mkdir -p build_coverage
cd build_coverage

# Configure with coverage flags
echo ""
echo "Step 2: Configuring CMake with coverage flags..."
cmake -DCMAKE_BUILD_TYPE=Debug \
      -DENABLE_COVERAGE=ON \
      ..

# Build the project
echo ""
echo "Step 3: Building project with coverage instrumentation..."
make -j$(nproc 2>/dev/null || sysctl -n hw.ncpu 2>/dev/null || echo 4)

# Initialize coverage baseline
echo ""
echo "Step 4: Initializing coverage baseline..."
lcov --capture --initial --directory . --output-file coverage_base.info

# Run tests
echo ""
echo "Step 5: Running tests..."
./rummikub_tests_exec || {
    echo "Warning: Some tests failed, but continuing with coverage report..."
}

# Capture coverage data
echo ""
echo "Step 6: Capturing coverage data..."
lcov --capture --directory . --output-file coverage_test.info

# Combine baseline and test coverage
echo ""
echo "Step 7: Combining coverage data..."
lcov --add-tracefile coverage_base.info \
     --add-tracefile coverage_test.info \
     --output-file coverage_total.info

# Filter out system headers and dependencies
echo ""
echo "Step 8: Filtering coverage data..."
lcov --remove coverage_total.info \
     '/usr/*' \
     '*/build_coverage/_deps/*' \
     '*/test/*' \
     --output-file coverage_filtered.info

# Generate HTML report
echo ""
echo "Step 9: Generating HTML coverage report..."
genhtml coverage_filtered.info \
        --output-directory coverage_html \
        --title "Rummikub Test Coverage" \
        --legend \
        --show-details \
        --branch-coverage

# Display summary
echo ""
echo "=========================================="
echo "Coverage Report Summary"
echo "=========================================="
lcov --list coverage_filtered.info

echo ""
echo "=========================================="
echo "Branch Coverage Summary"
echo "=========================================="
lcov --list coverage_filtered.info | grep -E "(Lines|Branches)"

echo ""
echo "=========================================="
echo "Coverage report generated successfully!"
echo "Open coverage_html/index.html in your browser"
echo "=========================================="
echo ""
echo "To view the report, run:"
echo "  xdg-open build_coverage/coverage_html/index.html  # Linux"
echo "  open build_coverage/coverage_html/index.html      # MacOS"
echo ""

# Optionally open the report automatically
if [[ "$1" == "--open" ]]; then
    if command -v xdg-open &> /dev/null; then
        xdg-open coverage_html/index.html
    elif command -v open &> /dev/null; then
        open coverage_html/index.html
    else
        echo "Cannot automatically open browser. Please open coverage_html/index.html manually."
    fi
fi
