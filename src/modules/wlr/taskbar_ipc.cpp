#include "modules/wlr/taskbar_ipc.hpp"

#include <algorithm>
#include <unordered_set>

namespace waybar::modules::wlr::ipc {
namespace {

std::string string_member(const Json::Value& value, const char* name) {
  const auto& member = value[name];
  return member.isString() ? member.asString() : "";
}

void append_workspace(Tree& tree, const std::string& name) {
  if (name.empty() || std::ranges::any_of(tree.workspaces, [&](const auto& workspace) {
        return workspace.name == name;
      })) {
    return;
  }
  tree.workspaces.push_back({name});
}

void append_window(Tree& tree, std::unordered_set<std::int64_t>& seen_ids, const Json::Value& node,
                   const std::string& fallback_workspace) {
  if (!node.isObject()) {
    return;
  }

  const auto id = node["id"].asInt64();
  if (id == 0 || !seen_ids.insert(id).second) {
    return;
  }

  auto app_id = string_member(node, "app_id");
  if (app_id.empty()) {
    app_id = string_member(node, "identifier");
  }
  auto workspace = string_member(node, "workspace");
  if (workspace.empty()) {
    workspace = fallback_workspace;
  }
  append_workspace(tree, workspace);
  tree.windows.push_back({id, std::move(app_id), string_member(node, "name"), std::move(workspace),
                          node["sticky"].asBool()});
}

}  // namespace

Tree parse_tree(const Json::Value& root) {
  Tree tree;
  std::unordered_set<std::int64_t> seen_ids;

  for (const auto& output : root["nodes"]) {
    for (const auto& workspace : output["nodes"]) {
      if (workspace["type"].isString() && workspace["type"].asString() != "workspace") {
        continue;
      }
      const auto workspace_name = string_member(workspace, "name");
      append_workspace(tree, workspace_name);
      for (const auto& window : workspace["floating_nodes"]) {
        append_window(tree, seen_ids, window, workspace_name);
      }
      for (const auto& window : workspace["nodes"]) {
        if (!window.isObject()) {
          continue;
        }
        const auto type = string_member(window, "type");
        if (type == "floating_con" || type == "con") {
          append_window(tree, seen_ids, window, workspace_name);
        }
      }
    }
  }
  return tree;
}

std::string parse_focused_workspace(const Json::Value& workspaces) {
  for (const auto& workspace : workspaces) {
    if (workspace["focused"].asBool()) {
      return string_member(workspace, "name");
    }
  }
  return "";
}

std::vector<std::optional<std::size_t>> match_tasks(const std::vector<TaskIdentity>& tasks,
                                                    const std::vector<Window>& windows) {
  std::vector<std::optional<std::size_t>> matches(tasks.size());
  std::vector<bool> used(windows.size());

  for (std::size_t task_index = 0; task_index < tasks.size(); ++task_index) {
    int best_score = 0;
    std::optional<std::size_t> best_window;
    const auto& task = tasks[task_index];

    for (std::size_t window_index = 0; window_index < windows.size(); ++window_index) {
      if (used[window_index]) {
        continue;
      }
      const auto& window = windows[window_index];
      const bool same_app = !task.app_id.empty() && task.app_id == window.app_id;
      const bool same_title = !task.title.empty() && task.title == window.title;
      const bool different_known_apps = !task.app_id.empty() && !window.app_id.empty() && !same_app;
      if (different_known_apps) {
        continue;
      }
      const int score = same_app && same_title ? 3 : same_app ? 2 : same_title ? 1 : 0;
      if (score > best_score) {
        best_score = score;
        best_window = window_index;
      }
    }

    if (best_window) {
      matches[task_index] = *best_window;
      used[*best_window] = true;
    }
  }

  return matches;
}

}  // namespace waybar::modules::wlr::ipc
