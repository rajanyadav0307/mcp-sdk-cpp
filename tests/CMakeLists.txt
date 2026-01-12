include(FetchContent)
FetchContent_Declare(
  catch2
  URL https://github.com/catchorg/Catch2/archive/refs/tags/v3.5.4.tar.gz
)
FetchContent_MakeAvailable(catch2)

add_executable(mcp_tests
  unit/jsonrpc_codec_tests.cpp
  contract/lifecycle_initialize_tests.cpp
  contract/tools_tests.cpp
  contract/resources_tests.cpp
  contract/prompts_tests.cpp
)
target_include_directories(mcp_tests PRIVATE
  ${PROJECT_SOURCE_DIR}
  ${PROJECT_SOURCE_DIR}/tests
)


target_link_libraries(mcp_tests PRIVATE mcp Catch2::Catch2WithMain)

include(CTest)
include(Catch)
catch_discover_tests(mcp_tests)
