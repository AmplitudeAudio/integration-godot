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
#include <godot_cpp/variant/dictionary.hpp>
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
} //namespace

void AmplitudeSettings::register_settings() {
	const AmplitudeConfig defaults;

	register_setting(keys::kBuildPath, String(defaults.build_path.c_str()), Variant::STRING, PROPERTY_HINT_DIR);
	register_setting(keys::kSourcesPath, String(defaults.sources_path.c_str()), Variant::STRING, PROPERTY_HINT_DIR);
	register_setting(keys::kConfigFile, String(defaults.config_file.c_str()), Variant::STRING);
	register_setting(keys::kInitBanks, to_packed(defaults.init_banks), Variant::PACKED_STRING_ARRAY);
	register_setting(keys::kPlugins, to_packed(defaults.plugins), Variant::PACKED_STRING_ARRAY);
	register_setting(keys::kPluginSearchPaths, to_packed(defaults.plugin_search_paths), Variant::PACKED_STRING_ARRAY);
	register_setting(keys::kUnitsPerMeter, static_cast<double>(defaults.units_per_meter), Variant::FLOAT,
			PROPERTY_HINT_RANGE, "0.001,1000,0.001");
	register_setting(keys::kFileSystemTimeoutMs, static_cast<int64_t>(defaults.file_system_timeout_ms), Variant::INT);
	register_setting(keys::kAutostart, defaults.autostart, Variant::BOOL);
	register_setting(keys::kSuspendOnFocusLoss, defaults.suspend_on_focus_loss, Variant::BOOL);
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

	return config;
}

} //namespace godot
