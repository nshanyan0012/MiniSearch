cmake_minimum_required(VERSION 3.16)
project(MiniSearch LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

add_compile_options(-Wall -Wextra -Wpedantic)

add_library(minisearch_core
  src/Tokenizer.cpp
  src/InvertedIndex.cpp
  src/Scorer.cpp
  src/SearchEngine.cpp)
target_include_directories(minisearch_core PUBLIC include)

add_executable(minisearch src/main.cpp)
target_link_libraries(minisearch PRIVATE minisearch_core)

enable_testing()
add_executable(minisearch_tests tests/test_minisearch.cpp)
target_link_libraries(minisearch_tests PRIVATE minisearch_core)
target_compile_options(minisearch_tests PRIVATE -UNDEBUG)
add_test(NAME minisearch_tests COMMAND minisearch_tests)
