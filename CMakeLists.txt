# Specify the minimum required version of CMake for this project.
# This ensures compatibility with the specified version and newer.
cmake_minimum_required(VERSION 3.6)

# Define the project name.
project(Rummikub_Extreme)

# Use C++20
set(CMAKE_CXX_STANDARD 20)


# ================================
# CPM bootstrap (robust)
# ================================
# Download a known CPM version at configure time and include it.
set(CPM_DOWNLOAD_VERSION 0.39.0)
set(CPM_DOWNLOAD_LOCATION "${CMAKE_BINARY_DIR}/cmake/CPM.cmake")

if(NOT EXISTS "${CPM_DOWNLOAD_LOCATION}")
    message(STATUS "Downloading CPM.cmake v${CPM_DOWNLOAD_VERSION}...")
    file(DOWNLOAD
            https://github.com/cpm-cmake/CPM.cmake/releases/latest/download/CPM.cmake
            "${CMAKE_BINARY_DIR}/CPM.cmake"
    )
endif()
# Include CPM to allow adding external dependencies easily.
include("${CMAKE_BINARY_DIR}/CPM.cmake")

# --- Option ---

# --- Dependencies ---

# SFML
include(FetchContent)

FetchContent_Declare(
    SFML
    GIT_REPOSITORY https://github.com/SFML/SFML.git
    GIT_TAG 3.0.2
    GIT_SHALLOW ON
)
set(SFML_BUILD_EXAMPLES OFF)
set(SFML_BUILD_TESTS OFF)
FetchContent_MakeAvailable(SFML)


# Add nlohmann/json for JSON parsing.
CPMAddPackage(
    NAME nlohmann_json
    GITHUB_REPOSITORY nlohmann/json
    VERSION 3.11.3
)

# sockpp
CPMAddPackage(
    NAME sockpp
    GITHUB_REPOSITORY fpagliughi/sockpp
    VERSION 1.0.0
)

# testing
enable_testing()

CPMAddPackage(
    NAME googletest
    GITHUB_REPOSITORY google/googletest
    GIT_TAG v1.15.0           # or another tag you like
    OPTIONS
        "INSTALL_GTEST OFF"   # optional, avoids install targets
)


# ================================
# Executables
# ================================

# client

file(GLOB_RECURSE CLIENT_SOURCES "${CMAKE_SOURCE_DIR}/src/client/*.cpp")
add_executable(client ${CLIENT_SOURCES})
# Link SFML, nlohmann_json, and sockpp to client
# target_link_libraries(client PRIVATE SFML::Graphics SFML::Window SFML::System SFML::Audio)
target_link_libraries(client PRIVATE
    sfml-graphics
    sfml-window
    sfml-system
    sfml-audio
)
target_link_libraries(client PRIVATE nlohmann_json::nlohmann_json)
target_link_libraries(client PRIVATE sockpp)

# server
file(GLOB_RECURSE SERVER_SOURCES "${CMAKE_SOURCE_DIR}/src/server/*.cpp")
add_executable(server ${SERVER_SOURCES})
# Link nlohmann_json and sockpp to server
target_link_libraries(server PRIVATE nlohmann_json::nlohmann_json)
target_link_libraries(server PRIVATE sockpp)



# manual test (existing one with prints and its own main)
file(GLOB_RECURSE MANUAL_TEST_SOURCES "${CMAKE_SOURCE_DIR}/src/test/test_*.cpp")
add_executable(manual_tests ${MANUAL_TEST_SOURCES})
target_link_libraries(manual_tests PRIVATE
    nlohmann_json::nlohmann_json
    sockpp
    CommonLib
)

# gtest-based tests: files that contain TEST(..) but NO main()
file(GLOB_RECURSE GTEST_SOURCES "${CMAKE_SOURCE_DIR}/src/test/gtest_*.cpp")

# Add server implementation files needed for tests (exclude main.cpp)
file(GLOB_RECURSE SERVER_TEST_SOURCES "${CMAKE_SOURCE_DIR}/src/server/*.cpp")

# Create a library for the server logic (excluding main.cpp)
list(FILTER SERVER_TEST_SOURCES EXCLUDE REGEX ".*main\\.cpp$")
add_library(ServerLib ${SERVER_TEST_SOURCES})
target_link_libraries(ServerLib PRIVATE nlohmann_json::nlohmann_json sockpp CommonLib pthread)

add_executable(rummikub_tests_exec ${GTEST_SOURCES})
target_link_libraries(rummikub_tests_exec PRIVATE
    ServerLib # Link against the server library
    nlohmann_json::nlohmann_json
    sockpp
    CommonLib
    GTest::gtest_main
    pthread
)

add_test(NAME rummikub_tests COMMAND rummikub_tests_exec)




# Common library (header only)
add_library(CommonLib INTERFACE)
target_include_directories(CommonLib INTERFACE ${CMAKE_SOURCE_DIR}/src)

# Link common to executables that need it
target_link_libraries(client PRIVATE CommonLib)
target_link_libraries(server PRIVATE CommonLib)
target_link_libraries(rummikub_tests_exec PRIVATE CommonLib)

# Pthread (for Linux)
target_link_libraries(server PRIVATE pthread)
target_link_libraries(client PRIVATE pthread)



# Generate compile_commands.json automatically
set(CMAKE_EXPORT_COMPILE_COMMANDS ON CACHE BOOL "" FORCE)