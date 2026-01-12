cmake_minimum_required(VERSION 3.20)
project(mcp_cpp VERSION 0.3.0 LANGUAGES CXX)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

# Workaround: some FetchContent deps still declare very old cmake_minimum_required()
# New CMake versions reject compatibility < 3.5.
set(CMAKE_POLICY_VERSION_MINIMUM 3.5)

option(MCP_BUILD_TESTS "Build tests" ON)
option(MCP_BUILD_EXAMPLES "Build examples" ON)
option(MCP_STRICT_SCHEMA_DEFAULT "Default strict schema validation for tools" OFF)

# ON: FetchContent deps (easy local dev).
# OFF: find_package deps (required for proper install/export / Style-2).
option(MCP_USE_FETCHCONTENT_DEPS "Use FetchContent for dependencies" ON)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if (MCP_USE_FETCHCONTENT_DEPS)
  include(FetchContent)

  FetchContent_Declare(
    nlohmann_json
    URL https://github.com/nlohmann/json/releases/download/v3.11.3/json.tar.xz
  )
  FetchContent_MakeAvailable(nlohmann_json)

  FetchContent_Declare(
    cpp_httplib
    URL https://github.com/yhirose/cpp-httplib/archive/refs/tags/v0.15.3.tar.gz
  )
  FetchContent_MakeAvailable(cpp_httplib)

  # Prevent dependency projects from adding install/export rules that can break our packaging
  set(CMAKE_SKIP_INSTALL_RULES ON)
FetchContent_Declare(
  json_schema_validator
  URL https://github.com/pboettch/json-schema-validator/archive/refs/tags/2.4.0.tar.gz
)
  FetchContent_MakeAvailable(json_schema_validator)
  set(CMAKE_SKIP_INSTALL_RULES OFF)

else()
  # Packaging/consumer mode: deps must be installed (vcpkg/Conan/system)
  find_package(nlohmann_json CONFIG REQUIRED)
  find_package(httplib CONFIG REQUIRED)
  find_package(nlohmann_json_schema_validator CONFIG REQUIRED)
endif()

add_library(mcp
  src/jsonrpc/codec.cpp
  src/jsonrpc/errors.cpp
  src/protocol/dispatcher.cpp
  src/protocol/session.cpp
  src/protocol/server.cpp
  src/protocol/methods_lifecycle.cpp
  src/protocol/methods_tools.cpp
  src/protocol/methods_resources.cpp
  src/protocol/methods_prompts.cpp
  src/protocol/methods_logging.cpp
  src/protocol/methods_cancellation.cpp
  src/protocol/schema.cpp
  src/protocol/rate_limiter.cpp
  src/transport/stdio_transport.cpp
  src/transport/http_streamable_transport.cpp
)

# IMPORTANT: installable/exportable include dirs
target_include_directories(mcp
  PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)

target_link_libraries(mcp
  PUBLIC nlohmann_json::nlohmann_json
  PUBLIC httplib::httplib
  PUBLIC nlohmann_json_schema_validator
)

target_compile_definitions(mcp PUBLIC MCP_STRICT_SCHEMA_DEFAULT=$<BOOL:${MCP_STRICT_SCHEMA_DEFAULT}>)

if (MSVC)
  target_compile_options(mcp PRIVATE /W4 /permissive-)
else()
  target_compile_options(mcp PRIVATE -Wall -Wextra -Wpedantic)
endif()

# -----------------------------
# Install + CMake package export (Style-2 find_package)
# Only valid when deps come from find_package (not FetchContent)
# -----------------------------
if (NOT MCP_USE_FETCHCONTENT_DEPS)
  install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/include/
          DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})

  install(TARGETS mcp
          EXPORT mcpTargets
          ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
          LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
          RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
          INCLUDES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})

  install(EXPORT mcpTargets
          FILE mcpTargets.cmake
          NAMESPACE mcp::
          DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/mcp)

  write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/mcpConfigVersion.cmake"
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion
  )

  configure_package_config_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/cmake/mcpConfig.cmake.in"
    "${CMAKE_CURRENT_BINARY_DIR}/mcpConfig.cmake"
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/mcp
  )

  install(FILES
          "${CMAKE_CURRENT_BINARY_DIR}/mcpConfig.cmake"
          "${CMAKE_CURRENT_BINARY_DIR}/mcpConfigVersion.cmake"
          DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/mcp)
endif()

if (MCP_BUILD_EXAMPLES)
  add_subdirectory(examples)
endif()

if (MCP_BUILD_TESTS)
  enable_testing()
  add_subdirectory(tests)
endif()
