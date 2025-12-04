# Distributed under the OSI-approved BSD 3-Clause License.  See accompanying
# file Copyright.txt or https://cmake.org/licensing for details.

cmake_minimum_required(VERSION 3.5)

file(MAKE_DIRECTORY
  "/home/dajabaidu/heap-heap-hurray/build_coverage/_deps/googletest-src"
  "/home/dajabaidu/heap-heap-hurray/build_coverage/_deps/googletest-build"
  "/home/dajabaidu/heap-heap-hurray/build_coverage/_deps/googletest-subbuild/googletest-populate-prefix"
  "/home/dajabaidu/heap-heap-hurray/build_coverage/_deps/googletest-subbuild/googletest-populate-prefix/tmp"
  "/home/dajabaidu/heap-heap-hurray/build_coverage/_deps/googletest-subbuild/googletest-populate-prefix/src/googletest-populate-stamp"
  "/home/dajabaidu/heap-heap-hurray/build_coverage/_deps/googletest-subbuild/googletest-populate-prefix/src"
  "/home/dajabaidu/heap-heap-hurray/build_coverage/_deps/googletest-subbuild/googletest-populate-prefix/src/googletest-populate-stamp"
)

set(configSubDirs )
foreach(subDir IN LISTS configSubDirs)
    file(MAKE_DIRECTORY "/home/dajabaidu/heap-heap-hurray/build_coverage/_deps/googletest-subbuild/googletest-populate-prefix/src/googletest-populate-stamp/${subDir}")
endforeach()
if(cfgdir)
  file(MAKE_DIRECTORY "/home/dajabaidu/heap-heap-hurray/build_coverage/_deps/googletest-subbuild/googletest-populate-prefix/src/googletest-populate-stamp${cfgdir}") # cfgdir has leading slash
endif()
