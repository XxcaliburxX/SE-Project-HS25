# CMake generated Testfile for 
# Source directory: /home/dajabaidu/heap-heap-hurray
# Build directory: /home/dajabaidu/heap-heap-hurray/build_coverage
# 
# This file includes the relevant testing commands required for 
# testing this directory and lists subdirectories to be tested as well.
add_test(rummikub_tests "/home/dajabaidu/heap-heap-hurray/build_coverage/rummikub_tests_exec")
set_tests_properties(rummikub_tests PROPERTIES  _BACKTRACE_TRIPLES "/home/dajabaidu/heap-heap-hurray/CMakeLists.txt;157;add_test;/home/dajabaidu/heap-heap-hurray/CMakeLists.txt;0;")
subdirs("_deps/sfml-build")
subdirs("_deps/nlohmann_json-build")
subdirs("_deps/sockpp-build")
subdirs("_deps/googletest-build")
