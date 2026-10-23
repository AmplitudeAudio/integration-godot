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

#include "core/amplitude_settings.h"

#include <godot_cpp/classes/project_settings.hpp>
#include <map>

#include <godot_cpp/variant/array.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/utility_functions.hpp>
#include <godot_cpp/variant/packed_string_array.hpp>
#include <godot_cpp/variant/string.hpp>

#include "core/amplitude_settings_keys.h"

namespace godot {
namespace {
namespace keys = amplitude_godot::settings_keys;
using amplitude_godot::AmplitudeConfig;

void register_setting(const char *name, const Variant &default_value, Variant::Type type,
		PropertyHint hint = PROPERTY_HINT_NONE, const String &hint_string = "") {
	ProjectSettings *settings = ProjectSettings::get_singleton();

	if (!settings->has_setting(name)) {
		settings->set_setting(name, default_value);
	}

	settings->set_initial_value(name, default_value);

	Dictionary info;
	info["name"] = name;
	info["type"] = type;
	info["hint"] = hint;
	info["hint_string"] = hint_string;
	settings->add_property_info(info);
}

PackedStringArray to_packed(const std::vector<std::string> &values) {
	PackedStringArray result;
	for (const std::string &value : values) {
		result.push_back(String::utf8(value.c_str()));
	}
	return result;
}

std::vector<std::string> from_packed(const PackedStringArray &values) {
	std::vector<std::string> result;
	result.reserve(static_cast<size_t>(values.size()));
	for (int64_t i = 0; i < values.size(); ++i) {
		result.emplace_back(values[i].utf8().get_data());
	}
	return result;
}

std::string to_std(const Variant &value) {
	return std::string(static_cast<String>(value).utf8().get_data());
}

void register_float(const char *name, float value, const char *range) {
	register_setting(name, static_cast<double>(value), Variant::FLOAT, PROPERTY_HINT_RANGE, range);
}

/// Reads a Dictionary of String -> float. Bad entries get one warning each and are skipped.
std::map<std::string, float> read_amounts(const Variant &p_value, const char *p_setting) {
	std::map<std::string, float> result;
	if (p_value.get_type() != Variant::DICTIONARY) {
		UtilityFunctions::push_warning(String("[Amplitude] ") + p_setting + " must be a Dictionary, ignoring it");
		return result;
	}
	const Dictionary dict = p_value;
	const Array dict_keys = dict.keys();
	for (int64_t i = 0; i < dict_keys.size(); ++i) {
		const Variant key = dict_keys[i];
		const Variant value = dict[key];
		const bool key_ok = key.get_type() == Variant::STRING || key.get_type() == Variant::STRING_NAME;
		const bool value_ok = value.get_type() == Variant::FLOAT || value.get_type() == Variant::INT;
		if (!key_ok || !value_ok) {
			UtilityFunctions::push_warning(String("[Amplitude] ") + p_setting + ": entry \"" + String(key) + "\" must map a String to a number, skipping it");
			continue;
		}
		result[to_std(key)] = static_cast<float>(static_cast<double>(value));
	}
	return result;
}

float read_float(ProjectSettings *p_settings, const char *p_key) {
	return static_cast<float>(static_cast<double>(p_settings->get_setting_with_override(p_key)));
}
} //namespace

void AmplitudeSettings::register_settings() {
	const AmplitudeConfig defaults;

	register_setting(keys::kBuildPath, String(defaults.build_path.c_str()), Variant::STRING, PROPERTY_HINT_DIR);
	register_setting(keys::kSourcesPath, String(defaults.sources_path.c_str()), Variant::STRING, PROPERTY_HINT_DIR);
	register_setting(keys::kConfigFile, String(defaults.config_file.c_str()), Variant::STRING);
	register_setting(keys::kInitBanks, to_packed(defaults.init_banks), Variant::PACKED_STRING_ARRAY);
	register_setting(keys::kPlugins, to_packed(defaults.plugins), Variant::PACKED_STRING_ARRAY);
	register_setting(keys::kPluginSearchPaths, to_packed(defaults.plugin_search_paths), Variant::PACKED_STRING_ARRAY);
	// Description: "2D projects in pixels should set this (e.g. 100)". ProjectSettings has no description field.
	register_setting(keys::kUnitsPerMeter, static_cast<double>(defaults.units_per_meter), Variant::FLOAT,
			PROPERTY_HINT_RANGE, "0.001,1000,0.001");
	register_setting(keys::kFileSystemTimeoutMs, static_cast<int64_t>(defaults.file_system_timeout_ms), Variant::INT);
	register_setting(keys::kAutostart, defaults.autostart, Variant::BOOL);
	register_setting(keys::kSuspendOnFocusLoss, defaults.suspend_on_focus_loss, Variant::BOOL);

	const amplitude_godot::ObstructionConfig &obs = defaults.obstruction;
	register_float(keys::kObstructionDefaultAmount, obs.default_amount, "0,1,0.01");
	register_setting(keys::kObstructionMaterialAmounts, Dictionary(), Variant::DICTIONARY);
	register_setting(keys::kObstructionGroupAmounts, Dictionary(), Variant::DICTIONARY);
	register_float(keys::kObstructionMaxDistance, obs.occlusion.max_distance, "0,10000,0.1,or_greater");
	register_float(keys::kObstructionFullDistance, obs.occlusion.full_obstruction_distance, "0,10000,0.1,or_greater");
	register_setting(keys::kObstructionRayBudget, static_cast<int64_t>(obs.occlusion.ray_budget_per_frame), Variant::INT,
			PROPERTY_HINT_RANGE, "0,1024,1,or_greater");
	register_setting(keys::kObstructionIndirectRayCount, static_cast<int64_t>(obs.occlusion.indirect_ray_count), Variant::INT,
			PROPERTY_HINT_RANGE, "0,64,1,or_greater");
	register_float(keys::kObstructionIndirectRadius, obs.occlusion.indirect_radius, "0,100,0.01,or_greater");
	register_setting(keys::kObstructionRandomSeed, static_cast<int64_t>(obs.occlusion.random_seed), Variant::INT);
	register_float(keys::kObstructionAttackTime, obs.occlusion.attack_time, "0,10,0.001,or_greater");
	register_float(keys::kObstructionReleaseTime, obs.occlusion.release_time, "0,10,0.001,or_greater");
	register_setting(keys::kObstructionCollisionMask, static_cast<int64_t>(obs.collision_mask), Variant::INT,
			PROPERTY_HINT_LAYERS_3D_PHYSICS);
	register_setting(keys::kObstructionCollisionMask2D, static_cast<int64_t>(obs.collision_mask_2d), Variant::INT,
			PROPERTY_HINT_LAYERS_2D_PHYSICS);
	register_setting(keys::kObstructionDebugDraw, obs.debug_draw, Variant::BOOL);

	const amplitude_godot::ExportConfig export_defaults;
	register_setting(keys::kExportPackaging, static_cast<int64_t>(export_defaults.packaging), Variant::INT,
			PROPERTY_HINT_ENUM, "Loose,Ampk");
	register_setting(keys::kExportAmpkToolPath, String(export_defaults.ampk_tool_path.c_str()), Variant::STRING,
			PROPERTY_HINT_GLOBAL_FILE);
	register_setting(keys::kExportCompression, static_cast<int64_t>(export_defaults.compression), Variant::INT,
			PROPERTY_HINT_ENUM, "None,ZLib");
	register_setting(keys::kExportBlockSizeKb, static_cast<int64_t>(export_defaults.block_size_kb), Variant::INT,
			PROPERTY_HINT_RANGE, "1,65536,1");
}

amplitude_godot::AmplitudeConfig AmplitudeSettings::read() {
	ProjectSettings *settings = ProjectSettings::get_singleton();
	amplitude_godot::AmplitudeConfig config;

	config.build_path = to_std(settings->get_setting_with_override(keys::kBuildPath));
	config.sources_path = to_std(settings->get_setting_with_override(keys::kSourcesPath));
	config.config_file = to_std(settings->get_setting_with_override(keys::kConfigFile));
	config.init_banks = from_packed(settings->get_setting_with_override(keys::kInitBanks));
	config.plugins = from_packed(settings->get_setting_with_override(keys::kPlugins));
	config.plugin_search_paths = from_packed(settings->get_setting_with_override(keys::kPluginSearchPaths));
	config.units_per_meter = static_cast<float>(static_cast<double>(settings->get_setting_with_override(keys::kUnitsPerMeter)));
	config.file_system_timeout_ms = static_cast<int>(static_cast<int64_t>(settings->get_setting_with_override(keys::kFileSystemTimeoutMs)));
	config.autostart = static_cast<bool>(settings->get_setting_with_override(keys::kAutostart));
	config.suspend_on_focus_loss = static_cast<bool>(settings->get_setting_with_override(keys::kSuspendOnFocusLoss));

	amplitude_godot::ObstructionConfig &obs = config.obstruction;
	obs.default_amount = read_float(settings, keys::kObstructionDefaultAmount);
	obs.material_amounts = read_amounts(settings->get_setting_with_override(keys::kObstructionMaterialAmounts), "obstruction/material_amounts");
	obs.group_amounts = read_amounts(settings->get_setting_with_override(keys::kObstructionGroupAmounts), "obstruction/group_amounts");
	obs.occlusion.max_distance = read_float(settings, keys::kObstructionMaxDistance);
	obs.occlusion.full_obstruction_distance = read_float(settings, keys::kObstructionFullDistance);
	obs.occlusion.ray_budget_per_frame = static_cast<int>(static_cast<int64_t>(settings->get_setting_with_override(keys::kObstructionRayBudget)));
	obs.occlusion.indirect_ray_count = static_cast<int>(static_cast<int64_t>(settings->get_setting_with_override(keys::kObstructionIndirectRayCount)));
	obs.occlusion.indirect_radius = read_float(settings, keys::kObstructionIndirectRadius);
	obs.occlusion.random_seed = static_cast<uint32_t>(static_cast<int64_t>(settings->get_setting_with_override(keys::kObstructionRandomSeed)));
	obs.occlusion.attack_time = read_float(settings, keys::kObstructionAttackTime);
	obs.occlusion.release_time = read_float(settings, keys::kObstructionReleaseTime);
	obs.collision_mask = static_cast<uint32_t>(static_cast<int64_t>(settings->get_setting_with_override(keys::kObstructionCollisionMask)));
	obs.collision_mask_2d = static_cast<uint32_t>(static_cast<int64_t>(settings->get_setting_with_override(keys::kObstructionCollisionMask2D)));
	obs.debug_draw = static_cast<bool>(settings->get_setting_with_override(keys::kObstructionDebugDraw));

	return config;
}

} //namespace godot
