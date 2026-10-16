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

#include <string>
#include <vector>

#include "core/amplitude_config.h"

using amplitude_godot::AmplitudeConfig;
using amplitude_godot::package_path_for;
using amplitude_godot::plugin_library_name;

TEST_CASE("defaults match spec") {
	const AmplitudeConfig config;

	CHECK(config.build_path == "res://amplitude/build");
	CHECK(config.sources_path == "res://amplitude/sources");
	CHECK(config.config_file == "pc.config.amconfig");
	CHECK(config.init_banks == std::vector<std::string> {"init.ambank"});
	CHECK(config.plugins.empty());
	CHECK(config.plugin_search_paths.empty());
	CHECK(config.units_per_meter == doctest::Approx(1.0f));
	CHECK(config.file_system_timeout_ms == 5000);
	CHECK(config.autostart == true);
	CHECK(config.suspend_on_focus_loss == false);
}

TEST_CASE("package path strips trailing slash") {
	AmplitudeConfig config;

	config.build_path = "res://a/build/";
	CHECK(package_path_for(config) == "res://a/build.ampk");

	config.build_path = "res://a/build//";
	CHECK(package_path_for(config) == "res://a/build.ampk");

	config.build_path = "res://a/build";
	CHECK(package_path_for(config) == "res://a/build.ampk");
}

TEST_CASE("plugin name gets _d in debug only") {
	CHECK(plugin_library_name("ogg", true) == "ogg_d");
	CHECK(plugin_library_name("ogg", false) == "ogg");
}
