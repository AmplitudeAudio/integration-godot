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

#include "editor/amplitude_export_plugin.h"

#include "core/amplitude_config.h"
#include "core/amplitude_settings_keys.h"
#include "editor_model/export_rules.h"

#include <godot_cpp/classes/dir_access.hpp>
#include <godot_cpp/classes/file_access.hpp>
#include <godot_cpp/classes/os.hpp>
#include <godot_cpp/classes/project_settings.hpp>
#include <godot_cpp/classes/time.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

#include <functional>
#include <optional>
#include <string>
#include <vector>

using namespace godot;
namespace em = amplitude_godot::editor_model;
namespace keys = amplitude_godot::settings_keys;

namespace amplitude_godot::editor {

namespace {

constexpr uint64_t kAmpkTimeoutMs = 600000;
constexpr uint64_t kAmpkPollMs = 50;

std::string to_std(const String &p_value) {
	return std::string(p_value.utf8().get_data());
}

String to_godot(const std::string &p_value) {
	return String::utf8(p_value.c_str());
}

std::vector<std::string> features_to_std(const PackedStringArray &p_features) {
	std::vector<std::string> result;
	for (int64_t i = 0; i < p_features.size(); ++i) {
		result.push_back(to_std(p_features[i]));
	}
	return result;
}

/// A setting read against the export's features (not the editor's).
Variant read_setting(const char *p_key, const std::vector<std::string> &p_features, bool p_warn_on_ambiguity = false) {
	ProjectSettings *settings = ProjectSettings::get_singleton();
	if (p_warn_on_ambiguity) {
		// The game resolves overrides in Godot's own order, which can differ from the export's feature order.
		const std::vector<std::string> matches = em::matching_overrides(p_key, p_features, [settings](const std::string &p_name) {
			return settings->has_setting(to_godot(p_name));
		});
		if (matches.size() > 1) {
			std::string list;
			for (size_t i = 0; i < matches.size(); ++i) {
				list += (i == 0 ? "" : ", ") + matches[i];
			}
			UtilityFunctions::push_warning(to_godot("[Amplitude] export: several overrides of " + std::string(p_key) + " match this export (" + list + "); the game may pick a different one. Keep a single matching override."));
		}
	}
	const std::string key = em::pick_override(p_key, p_features, [settings](const std::string &p_name) {
		return settings->has_setting(to_godot(p_name));
	});
	return settings->get_setting(to_godot(key));
}

std::vector<std::string> read_string_list(const char *p_key, const std::vector<std::string> &p_features) {
	std::vector<std::string> result;
	const PackedStringArray values = read_setting(p_key, p_features, true);
	for (int64_t i = 0; i < values.size(); ++i) {
		result.push_back(to_std(values[i]));
	}
	return result;
}

std::string trim_trailing_slashes(std::string p_path) {
	while (!p_path.empty() && p_path.back() == '/') {
		p_path.pop_back();
	}
	return p_path;
}

bool has_feature(const std::vector<std::string> &p_features, const char *p_name) {
	for (const std::string &feature : p_features) {
		if (feature == p_name) {
			return true;
		}
	}
	return false;
}

const char *platform_dir(em::ExportPlatform p_platform) {
	switch (p_platform) {
		case em::ExportPlatform::Windows:
			return "windows";
		case em::ExportPlatform::Linux:
			return "linux";
		case em::ExportPlatform::MacOS:
			return "macos";
		case em::ExportPlatform::Android:
			return "android";
		case em::ExportPlatform::IOS:
			return "ios";
		default:
			return "";
	}
}

/// The architecture folders to search, in order. A macOS universal export has both (R6).
std::vector<std::string> arch_dirs(const std::vector<std::string> &p_features, bool &r_universal) {
	const bool arm64 = has_feature(p_features, "arm64");
	const bool x86_64 = has_feature(p_features, "x86_64");
	r_universal = has_feature(p_features, "universal") || (arm64 && x86_64);
	if (r_universal) {
		return { "arm64", "x86_64" };
	}
	if (arm64) {
		return { "arm64" };
	}
	return { "x86_64" };
}

bool is_skipped_name(const String &p_name) {
	return p_name.ends_with(".import") || p_name == ".gitkeep";
}

/// Every file under p_dir (a res:// or absolute folder), as paths relative to it, skipping ".import" and ".gitkeep".
void collect_files(const String &p_dir, const String &p_relative, std::vector<String> &r_files) {
	const String here = p_relative.is_empty() ? p_dir : p_dir.path_join(p_relative);
	const PackedStringArray files = DirAccess::get_files_at(here);
	for (int64_t i = 0; i < files.size(); ++i) {
		if (!is_skipped_name(files[i])) {
			r_files.push_back(p_relative.is_empty() ? files[i] : p_relative.path_join(files[i]));
		}
	}
	const PackedStringArray dirs = DirAccess::get_directories_at(here);
	for (int64_t i = 0; i < dirs.size(); ++i) {
		collect_files(p_dir, p_relative.is_empty() ? dirs[i] : p_relative.path_join(dirs[i]), r_files);
	}
}

/// Reads a whole file; false when it cannot be opened.
bool read_file(const String &p_path, PackedByteArray &r_bytes) {
	Ref<FileAccess> file = FileAccess::open(p_path, FileAccess::READ);
	if (file.is_null()) {
		return false;
	}
	r_bytes = file->get_buffer(static_cast<int64_t>(file->get_length()));
	return true;
}

void remove_tree(const String &p_dir) {
	const PackedStringArray dirs = DirAccess::get_directories_at(p_dir);
	for (int64_t i = 0; i < dirs.size(); ++i) {
		remove_tree(p_dir.path_join(dirs[i]));
	}
	const PackedStringArray files = DirAccess::get_files_at(p_dir);
	for (int64_t i = 0; i < files.size(); ++i) {
		DirAccess::remove_absolute(p_dir.path_join(files[i]));
	}
	DirAccess::remove_absolute(p_dir);
}

/// Deletes a temporary folder when it leaves scope, whatever the outcome.
struct TempDirGuard {
	String path;
	~TempDirGuard() {
		if (!path.is_empty() && DirAccess::dir_exists_absolute(path)) {
			remove_tree(path);
		}
	}
};

/// Reads what a finished process wrote to a pipe. Godot 4.3 pipes never set eof_reached after an empty read, so this
/// stops at the first empty buffer (or at a size cap) instead of looping on eof_reached.
String read_stream(const Ref<FileAccess> &p_stream) {
	constexpr int64_t kChunk = 4096;
	constexpr int64_t kMaxBytes = 64 * 1024;
	PackedByteArray all;
	if (p_stream.is_null()) {
		return String();
	}
	while (all.size() < kMaxBytes) {
		const PackedByteArray chunk = p_stream->get_buffer(kChunk);
		if (chunk.is_empty()) {
			break;
		}
		all.append_array(chunk);
	}
	return all.get_string_from_utf8().strip_edges();
}

String export_error(const String &p_cause, const String &p_fix) {
	return String("[Amplitude] export: ") + p_cause + ". " + p_fix;
}

/// Everything _export_begin needs, read once against the export's features.
struct ExportInputs {
	AmplitudeConfig config;
	std::vector<std::string> features;
	em::ExportPlatform platform = em::ExportPlatform::Other;
	bool debug = false;
	int packaging = 0;
	int compression = 0;
	int block_size_kb = 64;
	std::string ampk_tool_path;
};

ExportInputs read_inputs(const PackedStringArray &p_features, bool p_debug) {
	ExportInputs in;
	in.features = features_to_std(p_features);
	in.platform = em::platform_from_features(in.features);
	in.debug = p_debug;
	in.config.build_path = trim_trailing_slashes(to_std(read_setting(keys::kBuildPath, in.features, true)));
	in.config.sources_path = to_std(read_setting(keys::kSourcesPath, in.features, true));
	in.config.config_file = to_std(read_setting(keys::kConfigFile, in.features, true));
	in.config.plugins = read_string_list(keys::kPlugins, in.features);
	in.config.plugin_search_paths = read_string_list(keys::kPluginSearchPaths, in.features);
	in.packaging = static_cast<int>(static_cast<int64_t>(read_setting(keys::kExportPackaging, in.features)));
	in.compression = static_cast<int>(static_cast<int64_t>(read_setting(keys::kExportCompression, in.features)));
	in.block_size_kb = static_cast<int>(static_cast<int64_t>(read_setting(keys::kExportBlockSizeKb, in.features)));
	in.ampk_tool_path = to_std(read_setting(keys::kExportAmpkToolPath, in.features));
	return in;
}

/// Step 1: the build folder must be a res:// folder holding the config file.
bool validate_build_folder(const ExportInputs &p_in) {
	const String build = to_godot(p_in.config.build_path);
	if (!em::is_res_folder(p_in.config.build_path)) {
		UtilityFunctions::push_error(export_error("the build path \"" + build + "\" is not a res:// folder", "Fix amplitude_audio/project/build_path"));
		return false;
	}
	const String global = ProjectSettings::get_singleton()->globalize_path(build);
	if (!DirAccess::dir_exists_absolute(global)) {
		UtilityFunctions::push_error(export_error("the build folder \"" + build + "\" does not exist", "Build the Amplitude project, or fix amplitude_audio/project/build_path"));
		return false;
	}
	const String config = global.path_join(to_godot(p_in.config.config_file));
	if (!FileAccess::file_exists(config)) {
		UtilityFunctions::push_error(export_error("the engine configuration \"" + build.path_join(to_godot(p_in.config.config_file)) + "\" does not exist", "Build the Amplitude project, or fix amplitude_audio/engine/config_file"));
		return false;
	}
	return true;
}

/// Runs ampk to completion; the stderr text is returned in r_error on failure.
bool run_ampk(const std::string &p_tool, const std::vector<std::string> &p_argv, String &r_error) {
	PackedStringArray args;
	for (const std::string &arg : p_argv) {
		args.push_back(to_godot(arg));
	}
	OS *os = OS::get_singleton();
	const Dictionary process = os->execute_with_pipe(to_godot(p_tool), args);
	if (process.is_empty()) {
		r_error = "could not start \"" + to_godot(p_tool) + "\"";
		return false;
	}
	const int32_t pid = process["pid"];
	const Ref<FileAccess> err_stream = process.get("stderr", Variant());
	const Time *time = Time::get_singleton();
	const uint64_t start = time->get_ticks_msec();
	while (os->is_process_running(pid)) {
		if (time->get_ticks_msec() - start > kAmpkTimeoutMs) {
			os->kill(pid);
			r_error = "ampk did not finish within 10 minutes and was stopped";
			return false;
		}
		os->delay_msec(static_cast<int32_t>(kAmpkPollMs));
	}
	const int32_t raw_code = os->get_process_exit_code(pid);
	if (raw_code != 0) {
		// Godot 4.3 returns the raw wait status on Unix (exit code in the second byte).
		const bool windows = os->get_name() == String("Windows");
		const int32_t code = windows ? raw_code : ((raw_code >> 8) & 0xFF);
		const String text = read_stream(err_stream);
		r_error = "ampk failed with exit code " + String::num_int64(code) + (text.is_empty() ? String() : ": " + text);
		return false;
	}
	return true;
}

/// Copies the build folder (without ".import" files) to p_dest and creates the folders ampk requires.
bool stage_build_folder(const ExportInputs &p_in, const String &p_dest, String &r_error) {
	const String source = ProjectSettings::get_singleton()->globalize_path(to_godot(p_in.config.build_path));
	std::vector<String> files;
	collect_files(source, String(), files);
	for (const String &file : files) {
		const String target = p_dest.path_join(file);
		if (DirAccess::make_dir_recursive_absolute(target.get_base_dir()) != OK || DirAccess::copy_absolute(source.path_join(file), target) != OK) {
			r_error = "could not copy \"" + file + "\" to the temporary folder \"" + p_dest + "\"";
			return false;
		}
	}
	for (const std::string &folder : em::kAmpkRequiredFolders) {
		if (DirAccess::make_dir_recursive_absolute(p_dest.path_join(to_godot(folder))) != OK) {
			r_error = "could not create \"" + to_godot(folder) + "\" in the temporary folder \"" + p_dest + "\"";
			return false;
		}
	}
	return true;
}

} // namespace

String AmplitudeExportPlugin::_get_name() const {
	return "AmplitudeAudio";
}

namespace {

bool add_loose(EditorExportPlugin *p_plugin, const ExportInputs &p_in) {
	const String build = to_godot(p_in.config.build_path);
	const String global = ProjectSettings::get_singleton()->globalize_path(build);
	std::vector<String> files;
	collect_files(global, String(), files);
	for (const String &file : files) {
		PackedByteArray bytes;
		if (!read_file(global.path_join(file), bytes)) {
			UtilityFunctions::push_error(export_error("could not read \"" + build.path_join(file) + "\"", "Check the build folder in amplitude_audio/project/build_path"));
			return false;
		}
		p_plugin->add_file(build.path_join(file), bytes, false);
	}
	return true;
}

bool add_ampk(EditorExportPlugin *p_plugin, const ExportInputs &p_in) {
	const auto getenv = [](const std::string &p_name) -> std::optional<std::string> {
		OS *os = OS::get_singleton();
		if (!os->has_environment(to_godot(p_name))) {
			return std::nullopt;
		}
		return to_std(os->get_environment(to_godot(p_name)));
	};
	const auto exists = [](const std::string &p_path) { return FileAccess::file_exists(to_godot(p_path)); };
	const bool windows = OS::get_singleton()->get_name() == String("Windows");
	const std::optional<std::string> tool = em::resolve_ampk_tool(p_in.ampk_tool_path, getenv, exists, windows);
	if (!tool.has_value()) {
		UtilityFunctions::push_error(export_error("the ampk tool was not found", "Set amplitude_audio/export/ampk_tool_path, or set AM_SDK_PATH, or put ampk on PATH"));
		return false;
	}

	OS *os = OS::get_singleton();
	const String cache = os->get_cache_dir();
	TempDirGuard temp;
	temp.path = cache.path_join("amplitude_export_" + String::num_int64(os->get_process_id()));
	if (DirAccess::dir_exists_absolute(temp.path)) {
		remove_tree(temp.path);
	}
	const String staged = temp.path.path_join("build");
	String error;
	if (DirAccess::make_dir_recursive_absolute(staged) != OK) {
		UtilityFunctions::push_error(export_error("could not create the temporary folder \"" + temp.path + "\"", "Check the editor's cache folder"));
		return false;
	}
	if (!stage_build_folder(p_in, staged, error)) {
		UtilityFunctions::push_error(export_error(error, "Check the editor's cache folder and amplitude_audio/project/build_path"));
		return false;
	}
	const String output = temp.path.path_join("build.ampk");
	const std::vector<std::string> argv = em::ampk_argv(to_std(staged), to_std(output), p_in.compression, p_in.block_size_kb);
	if (!run_ampk(*tool, argv, error)) {
		UtilityFunctions::push_error(export_error(error, "Check amplitude_audio/export/ampk_tool_path, compression and block_size_kb"));
		return false;
	}
	PackedByteArray bytes;
	if (!read_file(output, bytes)) {
		UtilityFunctions::push_error(export_error("ampk did not produce \"" + output + "\"", "Check amplitude_audio/export/ampk_tool_path"));
		return false;
	}
	p_plugin->add_file(to_godot(package_path_for(p_in.config)), bytes, false);
	return true;
}

/// Step 4: ships every file of each plugin search folder next to the executable, at the folder's relative path.
bool add_search_paths(EditorExportPlugin *p_plugin, const ExportInputs &p_in) {
	for (const std::string &path : p_in.config.plugin_search_paths) {
		const String res = to_godot(trim_trailing_slashes(path));
		if (!em::is_res_folder(trim_trailing_slashes(path))) {
			UtilityFunctions::push_error(export_error("the plugin search path \"" + to_godot(path) + "\" is not a res:// folder", "Fix amplitude_audio/engine/plugin_search_paths"));
			return false;
		}
		const String global = ProjectSettings::get_singleton()->globalize_path(res);
		if (!DirAccess::dir_exists_absolute(global)) {
			UtilityFunctions::push_error(export_error("the plugin search path \"" + res + "\" does not exist", "Fix amplitude_audio/engine/plugin_search_paths"));
			return false;
		}
		const String relative = res.substr(6);
		std::vector<String> files;
		collect_files(global, String(), files);
		for (const String &file : files) {
			const String sub = file.get_base_dir();
			p_plugin->add_shared_object(global.path_join(file), PackedStringArray(), sub.is_empty() ? relative : relative.path_join(sub));
		}
	}
	return true;
}

/// Step 5: the first match of each codec plugin, in the addon's bin folder then in the search paths.
bool add_codec_plugins(EditorExportPlugin *p_plugin, const ExportInputs &p_in) {
	if (p_in.config.plugins.empty()) {
		return true;
	}
	if (p_in.platform == em::ExportPlatform::IOS || p_in.platform == em::ExportPlatform::Android) {
		UtilityFunctions::print("[Amplitude] export: codec plugins are not loaded on this platform, none are shipped");
		return true;
	}
	ProjectSettings *settings = ProjectSettings::get_singleton();
	bool universal = false;
	std::vector<String> folders;
	const std::vector<std::string> archs = arch_dirs(p_in.features, universal);
	for (const std::string &arch : archs) {
		folders.push_back(settings->globalize_path(String("res://addons/AmplitudeAudio/bin/") + platform_dir(p_in.platform) + "/" + to_godot(arch)));
	}
	for (const std::string &path : p_in.config.plugin_search_paths) {
		folders.push_back(settings->globalize_path(to_godot(trim_trailing_slashes(path))));
	}
	for (const std::string &name : p_in.config.plugins) {
		const String file = to_godot(em::plugin_library_file(name, p_in.platform, p_in.debug));
		bool found = false;
		for (size_t i = 0; i < folders.size() && !found; ++i) {
			const String candidate = folders[i].path_join(file);
			if (FileAccess::file_exists(candidate)) {
				p_plugin->add_shared_object(candidate, PackedStringArray(), String());
				found = true;
				if (universal && i < archs.size()) {
					UtilityFunctions::push_warning("[Amplitude] export: universal macOS export, shipped the codec plugin \"" + file + "\" from the " + to_godot(archs[i]) + " folder only");
				}
			}
		}
		if (!found) {
			UtilityFunctions::push_error(export_error("the codec plugin \"" + to_godot(name) + "\" (" + file + ") was not found in res://addons/AmplitudeAudio/bin/" + platform_dir(p_in.platform) + " or in the plugin search paths", "Build the plugin library, fix amplitude_audio/engine/plugins, or add its folder to amplitude_audio/engine/plugin_search_paths"));
			return false;
		}
	}
	return true;
}

} // namespace

void AmplitudeExportPlugin::_export_begin(const PackedStringArray &p_features, bool p_is_debug, const String &p_path, uint32_t p_flags) {
	const ExportInputs in = read_inputs(p_features, p_is_debug);
	if (in.platform == em::ExportPlatform::Other) {
		return;
	}
	if (!validate_build_folder(in)) {
		return;
	}
	const bool shipped = in.packaging == 1 ? add_ampk(this, in) : add_loose(this, in);
	if (!shipped || !add_search_paths(this, in)) {
		return;
	}
	add_codec_plugins(this, in);
}

void AmplitudeExportPlugin::_export_file(const String &p_path, const String &p_type, const PackedStringArray &p_features) {
	const std::vector<std::string> features = features_to_std(p_features);
	if (em::platform_from_features(features) == em::ExportPlatform::Other) {
		return;
	}
	const std::string build = trim_trailing_slashes(to_std(read_setting(keys::kBuildPath, features)));
	const std::string sources = trim_trailing_slashes(to_std(read_setting(keys::kSourcesPath, features)));
	if (em::should_skip_export_file(to_std(p_path), build, sources)) {
		skip();
	}
}

} // namespace amplitude_godot::editor
