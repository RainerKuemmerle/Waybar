#include "modules/wlr/taskbar_ipc.hpp"

#include <algorithm>

namespace waybar::modules::wlr::ipc {

Tree parse_tree(const Json::Value& root, pid_t pid) {
  Tree tree;

  // Every output lists all workspaces, so names and windows repeat once per output
  for (const auto& output : root["nodes"]) {
    for (const auto& workspace : output["nodes"]) {
      const auto name = workspace["name"].asString();
      if (std::ranges::find(tree.workspaces, name) == tree.workspaces.end()) {
        tree.workspaces.push_back(name);
      }
      for (const auto& window : workspace["floating_nodes"]) {
        for (const auto& handle : window["handles"]) {
          if (handle["pid"].asInt64() == pid) {
            tree.windows.insert_or_assign(handle["id"].asUInt(), name);
          }
        }
      }
    }
  }
  return tree;
}

}  // namespace waybar::modules::wlr::ipc
