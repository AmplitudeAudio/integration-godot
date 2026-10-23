// Copyright (c) 2024-present Sparky Studios. All rights reserved.
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//     http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

#include "doctest.h"

#include <map>
#include <set>

#include "editor_model/export_rules.h"

using namespace amplitude_godot::editor_model;
using Strings = std::vector<std::string>;

namespace {
auto exists_in(std::set<std::string> p_files) {
	return [p_files](const std::string &p_path) { return p_files.count(p_path) > 0; };
}
auto env_of(std::map<std::string, std::string> p_env) {
	return [p_env](const std::string &p_key) -> std::optional<std::string> {
		const auto it = p_env.find(p_key);
		return it == p_env.end() ? std::nullopt : std::optional<std::string>(it->second);
	};
}
} // namespace

TEST_CASE("platform_from_features") {
	CHECK(platform_from_features({ "template_release", "windows" }) == ExportPlatform::Windows);
	CHECK(platform_from_features({ "linuxbsd" }) == ExportPlatform::Linux);
	CHECK(platform_from_features({ "linux" }) == ExportPlatform::Linux);
	CHECK(platform_from_features({ "macos" }) == ExportPlatform::MacOS);
	CHECK(platform_from_features({ "android" }) == ExportPlatform::Android);
	CHECK(platform_from_features({ "ios" }) == ExportPlatform::IOS);
	CHECK(platform_from_features({ "web" }) == ExportPlatform::Other);
	CHECK(platform_from_features({}) == ExportPlatform::Other);
}

TEST_CASE("resolve_ampk_tool: configured path") {
	CHECK(resolve_ampk_tool("/t/ampk", env_of({}), exists_in({ "/t/ampk" }), false) == "/t/ampk");
	// A missing configured path does not fall back, even when the SDK has one.
	CHECK_FALSE(resolve_ampk_tool("/t/ampk", env_of({ { "AM_SDK_PATH", "/sdk" } }), exists_in({ "/sdk/bin/ampk" }), false).has_value());
}

TEST_CASE("resolve_ampk_tool: SDK then PATH") {
	CHECK(resolve_ampk_tool("", env_of({ { "AM_SDK_PATH", "/sdk" } }), exists_in({ "/sdk/bin/ampk" }), false) == "/sdk/bin/ampk");
	CHECK(resolve_ampk_tool("  ", env_of({ { "AM_SDK_PATH", "/sdk/" } }), exists_in({ "/sdk/bin/ampk" }), false) == "/sdk/bin/ampk");
	// The SDK wins over PATH.
	CHECK(resolve_ampk_tool("", env_of({ { "AM_SDK_PATH", "/sdk" }, { "PATH", "/x" } }), exists_in({ "/sdk/bin/ampk", "/x/ampk" }), false) == "/sdk/bin/ampk");
	CHECK(resolve_ampk_tool("", env_of({ { "AM_SDK_PATH", "/sdk" }, { "PATH", "/a::\"/b\" :/c" } }), exists_in({ "/b/ampk" }), false) == "/b/ampk");
	CHECK(resolve_ampk_tool("", env_of({ { "PATH", "/a:/b" } }), exists_in({ "/a/ampk", "/b/ampk" }), false) == "/a/ampk");
	CHECK_FALSE(resolve_ampk_tool("", env_of({ { "PATH", "/a" } }), exists_in({}), false).has_value());
	CHECK_FALSE(resolve_ampk_tool("", env_of({}), exists_in({ "/a/ampk" }), false).has_value());
}

TEST_CASE("resolve_ampk_tool: Windows uses .exe and ';'") {
	CHECK(resolve_ampk_tool("", env_of({ { "AM_SDK_PATH", "C:/sdk" } }), exists_in({ "C:/sdk/bin/ampk.exe" }), true) == "C:/sdk/bin/ampk.exe");
	CHECK(resolve_ampk_tool("", env_of({ { "PATH", "C:\\a;\"C:\\b\"" } }), exists_in({ "C:\\b/ampk.exe" }), true) == "C:\\b/ampk.exe");
	CHECK_FALSE(resolve_ampk_tool("", env_of({ { "AM_SDK_PATH", "C:/sdk" } }), exists_in({ "C:/sdk/bin/ampk" }), true).has_value());
}

TEST_CASE("ampk_argv") {
	CHECK(ampk_argv("/p/build/", "/o/build.ampk", 0, 64) == Strings{ "-q", "-c", "0", "-s", "64", "/p/build", "/o/build.ampk" });
	CHECK(ampk_argv("C:\\p\\build\\", "o.ampk", 1, 128) == Strings{ "-q", "-c", "1", "-s", "128", "C:\\p\\build", "o.ampk" });
	CHECK(ampk_argv("/p/build", "o.ampk", 1, 32)[5] == "/p/build");
}

TEST_CASE("plugin_library_file matches the SDK's dylib decorations") {
	CHECK(plugin_library_file("ogg", ExportPlatform::MacOS, false) == "libogg.dylib");
	CHECK(plugin_library_file("ogg", ExportPlatform::MacOS, true) == "libogg_d.dylib");
	CHECK(plugin_library_file("ogg", ExportPlatform::Linux, false) == "libogg.so");
	CHECK(plugin_library_file("ogg", ExportPlatform::Linux, true) == "libogg_d.so");
	CHECK(plugin_library_file("ogg", ExportPlatform::Android, false) == "libogg.so");
	CHECK(plugin_library_file("ogg", ExportPlatform::Android, true) == "libogg_d.so");
	CHECK(plugin_library_file("ogg", ExportPlatform::Windows, false) == "ogg.dll");
	CHECK(plugin_library_file("ogg", ExportPlatform::Windows, true) == "ogg_d.dll");
	CHECK(plugin_library_file("ogg", ExportPlatform::IOS, false) == "libogg.dylib");
	CHECK(plugin_library_file("ogg", ExportPlatform::Other, false) == "libogg.so");
}

TEST_CASE("is_res_folder") {
	CHECK(is_res_folder("res://a"));
	CHECK(is_res_folder("res://a/b/"));
	CHECK(is_res_folder("res://a..b"));
	CHECK_FALSE(is_res_folder("res://"));
	CHECK_FALSE(is_res_folder("/abs"));
	CHECK_FALSE(is_res_folder(""));
	CHECK_FALSE(is_res_folder("res://a/../b"));
	CHECK_FALSE(is_res_folder("res://.."));
}

TEST_CASE("should_skip_export_file") {
	const std::string build = "res://amplitude/build";
	const std::string sources = "res://amplitude/sources";
	CHECK(should_skip_export_file("res://amplitude/build/data/beep.wav", build, sources));
	CHECK(should_skip_export_file("res://amplitude/build/", build + "/", sources + "/") == true);
	CHECK(should_skip_export_file("res://amplitude/sources/a.json", build, sources));
	CHECK(should_skip_export_file("res://amplitude/sources/a.json", build + "/", sources + "/"));
	CHECK(should_skip_export_file("res://amplitude/build.ampk", build, sources));
	CHECK(should_skip_export_file("res://amplitude/build.ampk", build + "/", sources));
	CHECK_FALSE(should_skip_export_file("res://amplitude/buildings/x", build, sources));
	CHECK_FALSE(should_skip_export_file("res://amplitude/sourcesX/x", build, sources));
	CHECK_FALSE(should_skip_export_file("res://amplitude/build.ampk.bak", build, sources));
	CHECK_FALSE(should_skip_export_file("res://main.tscn", build, sources));
}

TEST_CASE("pick_override takes the first existing feature key") {
	const auto has = [](const std::string &p_key) { return p_key == "k.windows" || p_key == "k.release"; };
	CHECK(pick_override("k", { "release", "windows" }, has) == "k.release");
	CHECK(pick_override("k", { "windows", "release" }, has) == "k.windows");
	CHECK(pick_override("k", { "linux" }, has) == "k");
	CHECK(pick_override("k", {}, has) == "k");
}

TEST_CASE("matching_overrides lists every existing feature key in feature order") {
	const auto has = [](const std::string &p_key) { return p_key == "k.windows" || p_key == "k.release"; };
	CHECK(matching_overrides("k", { "release", "windows" }, has) == Strings{ "k.release", "k.windows" });
	CHECK(matching_overrides("k", { "windows", "release", "linux" }, has) == Strings{ "k.windows", "k.release" });
	CHECK(matching_overrides("k", { "windows", "linux" }, has) == Strings{ "k.windows" });
	CHECK(matching_overrides("k", { "linux" }, has).empty());
	CHECK(matching_overrides("k", {}, has).empty());
}

TEST_CASE("kAmpkRequiredFolders") {
	CHECK(kAmpkRequiredFolders.size() == 11);
	CHECK(kAmpkRequiredFolders.front() == "attenuators");
	CHECK(kAmpkRequiredFolders.back() == "environments");
}
