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

#include <cstdint>
#include <map>
#include <string>
#include <vector>

#include "spatial/occlusion_processor.h"

namespace amplitude_godot {

/// Obstruction / occlusion settings (amplitude_audio/obstruction/*).
struct ObstructionConfig {
	spatial::OcclusionSettings occlusion;
	float default_amount = 1.0f;
	std::map<std::string, float> material_amounts, group_amounts;
	uint32_t collision_mask = 0xFFFFFFFF, collision_mask_2d = 0xFFFFFFFF;
	bool debug_draw = false;
};

/// Export settings (amplitude_audio/export/*). They are read per export by the editor's export plugin, against the
/// export's features, so this struct only carries the defaults the settings are registered with.
struct ExportConfig {
	/// 0 = Loose, 1 = Ampk.
	int packaging = 0;
	std::string ampk_tool_path;
	/// 0 = None, 1 = ZLib (the ampk -c values).
	int compression = 0;
	int block_size_kb = 64;
};

/// Plain engine configuration, independent of Godot and the Amplitude SDK.
struct AmplitudeConfig {
	std::string build_path = "res://amplitude/build";
	std::string sources_path = "res://amplitude/sources";
	std::string config_file = "pc.config.amconfig";
	std::vector<std::string> init_banks = {"init.ambank"};
	std::vector<std::string> plugins;
	std::vector<std::string> plugin_search_paths;
	/// Scene units per metre. 2D projects in pixels should set this (e.g. 100).
	float units_per_meter = 1.0f;
	int file_system_timeout_ms = 5000;
	bool autostart = true;
	bool suspend_on_focus_loss = false;
	ObstructionConfig obstruction;
};

/// Returns build_path without trailing '/' characters, followed by ".ampk".
std::string package_path_for(const AmplitudeConfig &config);

/// Returns the plugin library base name, with "_d" appended in debug builds.
std::string plugin_library_name(const std::string &name, bool debug);

/// For a "res://" plugin search folder, returns its relative part appended to each default search directory (where an
/// exported game finds shared objects shipped with add_shared_object). Anything else gives an empty list.
std::vector<std::string> exported_plugin_search_dirs(const std::string &p_res_path, const std::vector<std::string> &p_default_dirs);

} // namespace amplitude_godot
