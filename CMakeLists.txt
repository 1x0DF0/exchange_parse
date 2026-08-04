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
  exchange_parse/load_env.cpp
)

target_include_directories(exchange_parse PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/exchange_parse
)

target_link_libraries(exchange_parse PRIVATE databento::databento)

if(WIN32)
  target_compile_definitions(exchange_parse PRIVATE NOMINMAX)
  # Ensure F5 runs this target's console app, not ALL_BUILD with no useful UI.
  set_property(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR} PROPERTY VS_STARTUP_PROJECT exchange_parse)
  # Keep the console open isn't possible via this prop; main() pauses itself.
  # User must set DATABENTO_API_KEY in Debugging → Environment (process-local).
  set_target_properties(exchange_parse PROPERTIES
    VS_DEBUGGER_COMMAND_ARGUMENTS ""
    # Merge with existing env; user adds DATABENTO_API_KEY in the UI or here:
    # VS_DEBUGGER_ENVIRONMENT "DATABENTO_API_KEY=db-..."
  )
endif()
