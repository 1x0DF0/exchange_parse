cmake_minimum_required(VERSION 3.24)

project(exchange_parse LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Official integration path: embed databento-cpp via FetchContent.
# Pulls sources + header-only deps (nlohmann_json, cpp-httplib, date).
# System deps still required: OpenSSL >= 3.0, zstd.
include(FetchContent)
FetchContent_Declare(
  databento
  GIT_REPOSITORY https://github.com/databento/databento-cpp.git
  GIT_TAG        main
)
FetchContent_MakeAvailable(databento)

add_executable(exchange_parse
  exchange_parse/main.cpp
)

target_link_libraries(exchange_parse PRIVATE databento::databento)

if(WIN32)
  target_compile_definitions(exchange_parse PRIVATE NOMINMAX)
endif()
