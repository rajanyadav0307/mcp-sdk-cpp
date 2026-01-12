#pragma once
#include <string>
#include <vector>
#include <memory>
#include <nlohmann/json.hpp>

namespace mcp::features {

struct Resource {
  std::string uri;
  std::string name;        // optional
  std::string description; // optional
  std::string mimeType;    // optional
  nlohmann::json annotations = nullptr; // optional
};

struct ResourceContents {
  std::string uri;
  std::string mimeType; // optional
  // Either `text` OR `blob` (base64) per spec; we model as JSON fields.
  nlohmann::json contents;
};

class ResourceProvider {
public:
  virtual ~ResourceProvider() = default;
  virtual std::pair<std::vector<Resource>, std::string> list_resources(const std::string& cursor) = 0;
  virtual ResourceContents read_resource(const std::string& uri) = 0;
};

using ResourceProviderPtr = std::shared_ptr<ResourceProvider>;

} // namespace mcp::features
