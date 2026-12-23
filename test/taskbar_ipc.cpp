#if __has_include(<catch2/catch_test_macros.hpp>)
#include <catch2/catch_test_macros.hpp>
#else
#include <catch2/catch.hpp>
#endif

#include <string>
#include <vector>

#include "modules/wlr/taskbar_ipc.hpp"

namespace taskbar_ipc = waybar::modules::wlr::ipc;

namespace {

void add_handle(Json::Value& window, int pid, Json::UInt id) {
  Json::Value handle;
  handle["pid"] = pid;
  handle["id"] = id;
  window["handles"].append(handle);
}

}  // namespace

TEST_CASE("taskbar IPC tree maps own toplevel handles to workspaces") {
  Json::Value root;
  // Every output repeats all workspaces and windows
  for (int output = 0; output < 2; ++output) {
    auto& workspaces = root["nodes"][output]["nodes"];
    workspaces[0]["name"] = "one";
    workspaces[1]["name"] = "two";
    // Same title, and one handle for each of two bars
    auto& first = workspaces[0]["floating_nodes"][0];
    first["name"] = "Same title";
    add_handle(first, 100, 0xff000001);
    add_handle(first, 100, 0xff000005);
    auto& second = workspaces[1]["floating_nodes"][0];
    second["name"] = "Same title";
    add_handle(second, 100, 0xff000002);
    // Ids are per client: another process may use the same one
    add_handle(second, 200, 0xff000001);
  }

  const auto tree = taskbar_ipc::parse_tree(root, 100);

  REQUIRE(tree.workspaces == std::vector<std::string>{"one", "two"});
  REQUIRE(tree.windows.size() == 3);
  REQUIRE(tree.windows.at(0xff000001) == "one");
  REQUIRE(tree.windows.at(0xff000005) == "one");
  REQUIRE(tree.windows.at(0xff000002) == "two");
}

TEST_CASE("taskbar IPC tree accepts windows without handles") {
  Json::Value root;
  auto& workspace = root["nodes"][0]["nodes"][0];
  workspace["name"] = "one";
  workspace["floating_nodes"][0]["handles"] = Json::Value(Json::arrayValue);
  workspace["floating_nodes"][1]["name"] = "none";

  const auto tree = taskbar_ipc::parse_tree(root, 100);

  REQUIRE(tree.workspaces.size() == 1);
  REQUIRE(tree.windows.empty());
}
