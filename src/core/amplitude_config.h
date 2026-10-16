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

#pragma once

#include <string>
#include <vector>

namespace amplitude_godot {

/// Plain engine configuration, independent of Godot and the Amplitude SDK.
struct AmplitudeConfig {
	std::string build_path = "res://amplitude/build";
	std::string sources_path = "res://amplitude/sources";
	std::string config_file = "pc.config.amconfig";
	std::vector<std::string> init_banks = {"init.ambank"};
	std::vector<std::string> plugins;
	std::vector<std::string> plugin_search_paths;
	float units_per_meter = 1.0f;
	int file_system_timeout_ms = 5000;
	bool autostart = true;
	bool suspend_on_focus_loss = false;
};

/// Returns build_path without trailing '/' characters, followed by ".ampk".
std::string package_path_for(const AmplitudeConfig &config);

/// Returns the plugin library base name, with "_d" appended in debug builds.
std::string plugin_library_name(const std::string &name, bool debug);

} // namespace amplitude_godot
