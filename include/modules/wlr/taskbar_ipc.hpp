#pragma once

#include <json/json.h>

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace waybar::modules::wlr::ipc {

struct Window {
  std::int64_t id;
  std::string app_id;
  std::string title;
  std::string workspace;
  bool sticky;
};

struct Workspace {
  std::string name;
};

struct Tree {
  std::vector<Workspace> workspaces;
  std::vector<Window> windows;
};

struct TaskIdentity {
  std::string app_id;
  std::string title;
};

Tree parse_tree(const Json::Value& root);
std::string parse_focused_workspace(const Json::Value& workspaces);
std::vector<std::optional<std::size_t>> match_tasks(const std::vector<TaskIdentity>& tasks,
                                                    const std::vector<Window>& windows);

}  // namespace waybar::modules::wlr::ipc
