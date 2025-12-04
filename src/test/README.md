# Rummikub Test Suite

This directory contains comprehensive tests for the Rummikub game implementation using Google Test (gtest).

## Test Files

### 1. `test_tile.cpp`
Tests for the `Tile` class and related functionality:
- Constructors (default and parameterized)
- JSON serialization/deserialization
- Tile equality and comparison operators
- Joker tiles and special tiles
- All tile colors

**Coverage:** 12 test cases

### 2. `test_tableset.cpp`
Tests for the `TableSet` class:
- Valid groups (same number, different colors)
- Valid runs (consecutive numbers, same color)
- Groups and runs with jokers
- JSON serialization/deserialization
- `has_same_tiles()` helper function
- Special effects (LOCKED, POISONED)
- Edge cases (empty sets, large runs)

**Coverage:** 18 test cases

### 3. `test_ruleengine.cpp`
Tests for the `RuleEngine` game logic:
- **Run validation:**
  - Valid runs (3-13 tiles, consecutive numbers, same color)
  - Runs with jokers (single and multiple)
  - Invalid runs (too few/many tiles, gaps, mixed colors)
- **Group validation:**
  - Valid groups (3-4 tiles, same number, different colors)
  - Groups with jokers
  - Invalid groups (duplicate colors, different numbers)
- **Set points calculation:**
  - Groups (number × count)
  - Runs (sum of numbers)
- **Minimum meld requirements** (30 points default)

**Coverage:** 40+ test cases

### 4. `test_customtypes.cpp`
Tests for custom types and enums:
- `TileColor` (RED, BLUE, YELLOW, BLACK, NONE)
- `TableSetType` (GROUP, RUN)
- `TableSetEffect` (LOCKED, POISONED, NONE)
- `SpecialType` (SUBJOKER, LOCK, LOOP, GOLD, BOMB, POISON, NONE)
- `GameStatePhase` (LOBBY, RUNNING, PAUSED, FINISHED)
- JSON serialization/deserialization for all enums
- `unixTimestamp()` function

**Coverage:** 15+ test cases

## Running Tests

### Quick Test Run
```bash
# Make scripts executable (first time only)
chmod +x run_tests.sh run_coverage.sh

# Run tests
./run_tests.sh
```

### Manual Build and Run
```bash
cd build
cmake ..
make rummikub_tests_exec
./rummikub_tests_exec
```

### Run Specific Tests
```bash
cd build
./rummikub_tests_exec --gtest_filter="TileTest.*"        # Only Tile tests
./rummikub_tests_exec --gtest_filter="RuleEngineTest.*"  # Only RuleEngine tests
./rummikub_tests_exec --gtest_filter="*Valid*"           # All tests with "Valid"
```

### Verbose Output
```bash
cd build
./rummikub_tests_exec --gtest_verbose
```

## Coverage Analysis

### Prerequisites
Install coverage tools:
```bash
# Ubuntu/Debian
sudo apt-get install lcov gcov

# Fedora/RHEL
sudo dnf install lcov gcc

# MacOS
brew install lcov
```

### Generate Coverage Report
```bash
# Run coverage analysis
./run_coverage.sh

# Or with automatic browser opening
./run_coverage.sh --open
```

This will:
1. Clean previous builds
2. Build with coverage instrumentation (`--coverage` flags)
3. Run all tests
4. Generate coverage data
5. Create HTML report in `build_coverage/coverage_html/`

### View Coverage Report
Open `build_coverage/coverage_html/index.html` in your browser:
```bash
# Linux
xdg-open build_coverage/coverage_html/index.html

# MacOS
open build_coverage/coverage_html/index.html

# Windows (WSL)
explorer.exe build_coverage/coverage_html/index.html
```

### Understanding Coverage Metrics

The coverage report shows:
- **Line Coverage:** Percentage of code lines executed
- **Function Coverage:** Percentage of functions called
- **Branch Coverage:** Percentage of conditional branches taken (if/else, switch, loops)

**Target Metrics:**
- Line Coverage: > 80%
- Branch Coverage: > 70%
- Critical paths (RuleEngine): > 95%

### Manual Coverage Commands
```bash
cd build_coverage

# Generate coverage data
lcov --capture --directory . --output-file coverage.info

# Filter out system headers
lcov --remove coverage.info '/usr/*' '_deps/*' 'test/*' --output-file coverage_filtered.info

# Generate HTML report
genhtml coverage_filtered.info --output-directory coverage_html --branch-coverage

# Show summary
lcov --list coverage_filtered.info
```

## Adding New Tests

### 1. Create Test File
Create a new file in `src/test/` with prefix `test_`:
```cpp
#include <gtest/gtest.h>
#include "your_header.h"

TEST(YourTestSuite, TestName) {
    // Arrange
    YourClass obj;
    
    // Act
    auto result = obj.method();
    
    // Assert
    EXPECT_EQ(result, expected_value);
}
```

### 2. Update CMakeLists.txt
Add your test file to the list in `CMakeLists.txt`:
```cmake
list(APPEND GTEST_SOURCES
    "${CMAKE_SOURCE_DIR}/src/test/test_yourfile.cpp"
)
```

### 3. Build and Run
```bash
cd build
cmake ..
make rummikub_tests_exec
./rummikub_tests_exec
```

## Common GTest Assertions

```cpp
// Equality
EXPECT_EQ(actual, expected);    // Continue on failure
ASSERT_EQ(actual, expected);    // Stop on failure

// Boolean
EXPECT_TRUE(condition);
EXPECT_FALSE(condition);

// Comparison
EXPECT_LT(val1, val2);  // Less than
EXPECT_LE(val1, val2);  // Less or equal
EXPECT_GT(val1, val2);  // Greater than
EXPECT_GE(val1, val2);  // Greater or equal

// Floating point
EXPECT_FLOAT_EQ(val1, val2);
EXPECT_NEAR(val1, val2, tolerance);

// Exceptions
EXPECT_THROW(statement, exception_type);
EXPECT_NO_THROW(statement);

// Strings
EXPECT_STREQ(str1, str2);
```

## Test Fixtures

For tests that share common setup:
```cpp
class MyTestFixture : public ::testing::Test {
protected:
    void SetUp() override {
        // Setup before each test
    }
    
    void TearDown() override {
        // Cleanup after each test
    }
    
    // Shared helper methods and data
    MyClass obj;
};

TEST_F(MyTestFixture, TestName) {
    // Use obj and helper methods
}
```

## CI/CD Integration

### GitHub Actions Example
```yaml
name: Tests

on: [push, pull_request]

jobs:
  test:
    runs-on: ubuntu-latest
    steps:
      - uses: actions/checkout@v3
      - name: Install dependencies
        run: sudo apt-get install -y lcov cmake g++
      - name: Run tests with coverage
        run: |
          chmod +x run_coverage.sh
          ./run_coverage.sh
      - name: Upload coverage
        uses: codecov/codecov-action@v3
        with:
          files: ./build_coverage/coverage_filtered.info
```

## Troubleshooting

### Tests Won't Compile
```bash
# Clean build
rm -rf build
mkdir build
cd build
cmake ..
make rummikub_tests_exec
```

### Coverage Data Missing
```bash
# Ensure you built with coverage enabled
cd build_coverage
cmake -DENABLE_COVERAGE=ON ..
make
```

### lcov Not Found
```bash
# Install lcov
sudo apt-get install lcov  # Ubuntu/Debian
brew install lcov           # MacOS
```

### Link Errors
Make sure all required source files are included in `CMakeLists.txt` under `SERVER_LIB_SOURCES`.

## Best Practices

1. **Test naming:** Use descriptive names: `TEST(Class, MethodName_Scenario_ExpectedResult)`
2. **Arrange-Act-Assert:** Structure tests clearly
3. **One assertion per test:** Keep tests focused
4. **Test edge cases:** Empty inputs, boundaries, invalid data
5. **Use fixtures:** Share setup code between related tests
6. **Mock dependencies:** Isolate units under test
7. **Maintain coverage:** Aim for >80% line coverage, >70% branch coverage

## Resources

- [Google Test Documentation](https://google.github.io/googletest/)
- [Google Test Primer](https://google.github.io/googletest/primer.html)
- [Advanced Google Test](https://google.github.io/googletest/advanced.html)
- [LCOV Documentation](http://ltp.sourceforge.net/coverage/lcov.php)
