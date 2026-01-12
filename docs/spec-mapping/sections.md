# Spec mapping + production hardening

## Hardening features
- Tool timeouts: `src/protocol/methods_tools.cpp`
- Cancellation tokens: `include/mcp/protocol/cancellation_token.h`, `src/protocol/methods_tools.cpp`, `src/protocol/methods_cancellation.cpp`
- Max message size: `include/mcp/protocol/server_options.h` + transports options
- Rate limiting: `include/mcp/protocol/rate_limiter.h`, `src/protocol/rate_limiter.cpp`, `src/protocol/server.cpp`
- Structured logs: `include/mcp/features/logging.h`, `src/protocol/server.cpp`
- Strict schema validation: `include/mcp/protocol/schema.h`, `src/protocol/schema.cpp`, `src/protocol/methods_tools.cpp`
- HTTP auth: `include/mcp/transport/http_streamable_transport.h`, `src/transport/http_streamable_transport.cpp`
