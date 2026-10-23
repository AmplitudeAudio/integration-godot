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

TEST_CASE("obstruction defaults match the spec") {
	const AmplitudeConfig config;
	const amplitude_godot::ObstructionConfig &obs = config.obstruction;

	CHECK(obs.default_amount == doctest::Approx(1.0f));
	CHECK(obs.material_amounts.empty());
	CHECK(obs.group_amounts.empty());
	CHECK(obs.occlusion.max_distance == doctest::Approx(50.0f));
	CHECK(obs.occlusion.full_obstruction_distance == doctest::Approx(10.0f));
	CHECK(obs.occlusion.ray_budget_per_frame == 16);
	CHECK(obs.occlusion.indirect_ray_count == 8);
	CHECK(obs.occlusion.indirect_radius == doctest::Approx(1.5f));
	CHECK(obs.occlusion.random_seed == 1337u);
	CHECK(obs.occlusion.attack_time == doctest::Approx(0.05f));
	CHECK(obs.occlusion.release_time == doctest::Approx(0.25f));
	CHECK(obs.collision_mask == 0xFFFFFFFFu);
	CHECK(obs.collision_mask_2d == 0xFFFFFFFFu);
	CHECK(obs.debug_draw == false);
}

TEST_CASE("exported_plugin_search_dirs appends the res folder to each default dir") {
	using amplitude_godot::exported_plugin_search_dirs;
	CHECK(exported_plugin_search_dirs("res://codecs", { "/a/MacOS", "/a/Frameworks" }) == std::vector<std::string>{ "/a/MacOS/codecs", "/a/Frameworks/codecs" });
	CHECK(exported_plugin_search_dirs("res://a/b/", { "/x/" }) == std::vector<std::string>{ "/x/a/b" });
	CHECK(exported_plugin_search_dirs("/abs/codecs", { "/a" }).empty());
	CHECK(exported_plugin_search_dirs("res://", { "/a" }).empty());
	CHECK(exported_plugin_search_dirs("res://a/../b", { "/a" }).empty());
}
