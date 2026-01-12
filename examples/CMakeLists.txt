add_executable(mcp_stdio_server server_stdio.cpp)
target_link_libraries(mcp_stdio_server PRIVATE mcp)

add_executable(mcp_http_server server_http.cpp)
target_link_libraries(mcp_http_server PRIVATE mcp)
