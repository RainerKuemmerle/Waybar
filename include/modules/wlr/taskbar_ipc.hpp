#pragma once

#include <json/json.h>
#include <sys/types.h>

#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace waybar::modules::wlr::ipc {

struct Tree {
  std::vector<std::string> workspaces;
  // Workspace name by the Wayland object id of the toplevel handle
  std::unordered_map<std::uint32_t, std::string> windows;
};

// Only considers toplevel handles owned by the process pid
Tree parse_tree(const Json::Value& root, pid_t pid);

}  // namespace waybar::modules::wlr::ipc
