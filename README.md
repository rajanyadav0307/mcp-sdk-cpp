# mcp-cpp (production-hardened)

Production-hardened C++ MCP SDK aligned to MCP **2025-11-25**.

Adds:
- Tool execution **timeouts**
- **Cancellation token** support for long operations
- **Max message size** limits + basic **rate limiting**
- **Structured logs** (request id, method, duration, outcome)
- **Strict JSON Schema validation** for tool arguments (optional)
- **HTTP authentication** (Bearer token) and Origin allowlist hook

## Build

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
ctest --test-dir build
```

## Run stdio server

```bash
./build/examples/mcp_stdio_server
```

## Run HTTP server (protected)

```bash
./build/examples/mcp_http_server --port 8080 --path /mcp --token mysecret
```

## Configuration
See `include/mcp/protocol/server_options.h`.
