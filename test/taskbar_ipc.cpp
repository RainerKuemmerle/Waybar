#if __has_include(<catch2/catch_test_macros.hpp>)
#include <catch2/catch_test_macros.hpp>
#else
#include <catch2/catch.hpp>
#endif

#include <optional>
#include <string>
#include <vector>

#include "modules/wlr/taskbar_ipc.hpp"

namespace taskbar_ipc = waybar::modules::wlr::ipc;

TEST_CASE("taskbar IPC tree preserves workspace order and window workspace") {
  Json::Value root;
  auto& output = root["nodes"].append(Json::Value(Json::objectValue));
  output["name"] = "DP-1";
  auto& first = output["nodes"].append(Json::Value(Json::objectValue));
  first["name"] = "one";
  first["type"] = "workspace";
  auto& second = output["nodes"].append(Json::Value(Json::objectValue));
  second["name"] = "two";
  second["type"] = "workspace";
  auto& window = first["floating_nodes"].append(Json::Value(Json::objectValue));
  window["id"] = 42;
  window["app_id"] = "org.example.App";
  window["name"] = "Window";
  window["workspace"] = "two";
  window["sticky"] = true;

  const auto tree = taskbar_ipc::parse_tree(root);

  REQUIRE(tree.workspaces.size() == 2);
  REQUIRE(tree.workspaces[0].name == "one");
  REQUIRE(tree.workspaces[1].name == "two");
  REQUIRE(tree.windows.size() == 1);
  REQUIRE(tree.windows[0].workspace == "two");
  REQUIRE(tree.windows[0].sticky);
}

TEST_CASE("taskbar IPC tree de-duplicates repeated output window nodes") {
  Json::Value root;
  for (const auto& output_name : {"DP-1", "HDMI-A-1"}) {
    auto& output = root["nodes"].append(Json::Value(Json::objectValue));
    output["name"] = output_name;
    auto& workspace = output["nodes"].append(Json::Value(Json::objectValue));
    workspace["name"] = "one";
    workspace["type"] = "workspace";
    auto& window = workspace["floating_nodes"].append(Json::Value(Json::objectValue));
    window["id"] = 7;
    window["identifier"] = "org.example.App";
    window["name"] = "Window";
    window["workspace"] = "one";
  }

  const auto tree = taskbar_ipc::parse_tree(root);

  REQUIRE(tree.workspaces.size() == 1);
  REQUIRE(tree.windows.size() == 1);
  REQUIRE(tree.windows[0].app_id == "org.example.App");
}

TEST_CASE("taskbar IPC matching consumes duplicate windows in IPC order") {
  const std::vector<taskbar_ipc::TaskIdentity> tasks{
      {"org.example.App", "Same title"},
      {"org.example.App", "Same title"},
      {"org.example.Other", "Different title"},
  };
  const std::vector<taskbar_ipc::Window> windows{
      {10, "org.example.App", "Same title", "one", false},
      {20, "org.example.App", "Same title", "two", false},
      {30, "org.example.Other", "Different title", "three", false},
  };

  const auto matches = taskbar_ipc::match_tasks(tasks, windows);

  REQUIRE(matches == std::vector<std::optional<std::size_t>>{0, 1, 2});
}

TEST_CASE("taskbar IPC matching prefers complete identity over app id alone") {
  const std::vector<taskbar_ipc::TaskIdentity> tasks{{"org.example.App", "Wanted"}};
  const std::vector<taskbar_ipc::Window> windows{
      {10, "org.example.App", "Other", "one", false},
      {20, "org.example.App", "Wanted", "two", false},
  };

  const auto matches = taskbar_ipc::match_tasks(tasks, windows);

  REQUIRE(matches == std::vector<std::optional<std::size_t>>{1});
}

TEST_CASE("taskbar IPC matching does not cross known app ids on title alone") {
  const std::vector<taskbar_ipc::TaskIdentity> tasks{{"org.example.One", "Same title"}};
  const std::vector<taskbar_ipc::Window> windows{
      {10, "org.example.Two", "Same title", "one", false},
  };

  const auto matches = taskbar_ipc::match_tasks(tasks, windows);

  REQUIRE_FALSE(matches[0]);
}

TEST_CASE("taskbar IPC workspace list reports the focused workspace") {
  Json::Value workspaces;
  auto& first = workspaces.append(Json::Value(Json::objectValue));
  first["name"] = "one";
  first["focused"] = false;
  auto& second = workspaces.append(Json::Value(Json::objectValue));
  second["name"] = "two";
  second["focused"] = true;

  REQUIRE(taskbar_ipc::parse_focused_workspace(workspaces) == "two");
}
