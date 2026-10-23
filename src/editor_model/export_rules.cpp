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

#include "editor_model/export_rules.h"

#include <algorithm>

namespace amplitude_godot::editor_model {

namespace {
std::string trim_trailing_slashes(std::string p_path) {
	while (!p_path.empty() && (p_path.back() == '/' || p_path.back() == '\\')) {
		p_path.pop_back();
	}
	return p_path;
}

std::string trim_trailing_slash(std::string p_path) {
	while (!p_path.empty() && p_path.back() == '/') {
		p_path.pop_back();
	}
	return p_path;
}

std::string trim_ws_and_quotes(const std::string &p_text) {
	const char *ws = " \t\r\n\"";
	const size_t b = p_text.find_first_not_of(ws);
	if (b == std::string::npos) {
		return {};
	}
	return p_text.substr(b, p_text.find_last_not_of(ws) - b + 1);
}

std::string join_path(const std::string &p_dir, const std::string &p_file) {
	if (p_dir.empty() || p_dir.back() == '/' || p_dir.back() == '\\') {
		return p_dir + p_file;
	}
	return p_dir + "/" + p_file;
}

bool starts_with(const std::string &p_text, const std::string &p_prefix) {
	return p_text.compare(0, p_prefix.size(), p_prefix) == 0;
}
} // namespace

ExportPlatform platform_from_features(const std::vector<std::string> &p_features) {
	for (const std::string &feature : p_features) {
		if (feature == "windows") {
			return ExportPlatform::Windows;
		}
		if (feature == "linuxbsd" || feature == "linux") {
			return ExportPlatform::Linux;
		}
		if (feature == "macos") {
			return ExportPlatform::MacOS;
		}
		if (feature == "android") {
			return ExportPlatform::Android;
		}
		if (feature == "ios") {
			return ExportPlatform::IOS;
		}
	}
	return ExportPlatform::Other;
}

std::optional<std::string> resolve_ampk_tool(const std::string &p_configured,
		const std::function<std::optional<std::string>(const std::string &)> &p_getenv,
		const std::function<bool(const std::string &)> &p_exists, bool p_windows) {
	if (p_configured.find_first_not_of(" \t\r\n") != std::string::npos) {
		return p_exists(p_configured) ? std::optional<std::string>(p_configured) : std::nullopt;
	}

	const std::string executable = p_windows ? "ampk.exe" : "ampk";

	const std::optional<std::string> sdk = p_getenv("AM_SDK_PATH");
	if (sdk && !sdk->empty()) {
		const std::string candidate = join_path(join_path(*sdk, "bin"), executable);
		if (p_exists(candidate)) {
			return candidate;
		}
	}

	const std::optional<std::string> path = p_getenv("PATH");
	if (!path || path->empty()) {
		return std::nullopt;
	}
	const char separator = p_windows ? ';' : ':';
	size_t start = 0;
	while (start <= path->size()) {
		size_t end = path->find(separator, start);
		if (end == std::string::npos) {
			end = path->size();
		}
		const std::string directory = trim_ws_and_quotes(path->substr(start, end - start));
		if (!directory.empty()) {
			const std::string candidate = join_path(directory, executable);
			if (p_exists(candidate)) {
				return candidate;
			}
		}
		start = end + 1;
	}
	return std::nullopt;
}

std::vector<std::string> ampk_argv(const std::string &p_project_dir, const std::string &p_output_file, int p_compression, int p_block_size_kb) {
	std::string project = trim_trailing_slashes(p_project_dir);
	if (project.empty() && !p_project_dir.empty()) {
		project = "/"; // A root keeps its separator.
	}
	return { "-q", "-c", std::to_string(p_compression), "-s", std::to_string(p_block_size_kb), project, p_output_file };
}

std::string plugin_library_file(const std::string &p_name, ExportPlatform p_platform, bool p_debug) {
	const std::string name = p_debug ? p_name + "_d" : p_name;
	switch (p_platform) {
		case ExportPlatform::Windows:
			return name + ".dll";
		case ExportPlatform::MacOS:
		case ExportPlatform::IOS:
			return "lib" + name + ".dylib";
		case ExportPlatform::Linux:
		case ExportPlatform::Android:
		case ExportPlatform::Other:
			break;
	}
	return "lib" + name + ".so";
}

bool is_res_folder(const std::string &p_path) {
	static const std::string prefix = "res://";
	if (!starts_with(p_path, prefix) || p_path.size() == prefix.size()) {
		return false;
	}
	size_t start = prefix.size();
	while (start <= p_path.size()) {
		size_t end = p_path.find('/', start);
		if (end == std::string::npos) {
			end = p_path.size();
		}
		if (p_path.compare(start, end - start, "..") == 0) {
			return false;
		}
		start = end + 1;
	}
	return true;
}

bool should_skip_export_file(const std::string &p_path, const std::string &p_build_path, const std::string &p_sources_path) {
	const std::string build = trim_trailing_slash(p_build_path);
	const std::string sources = trim_trailing_slash(p_sources_path);
	if (!build.empty() && (starts_with(p_path, build + "/") || p_path == build + ".ampk")) {
		return true;
	}
	return !sources.empty() && starts_with(p_path, sources + "/");
}

std::string pick_override(const std::string &p_key, const std::vector<std::string> &p_features, const std::function<bool(const std::string &)> &p_has_setting) {
	for (const std::string &feature : p_features) {
		const std::string candidate = p_key + "." + feature;
		if (p_has_setting(candidate)) {
			return candidate;
		}
	}
	return p_key;
}

std::vector<std::string> matching_overrides(const std::string &p_key, const std::vector<std::string> &p_features, const std::function<bool(const std::string &)> &p_has_setting) {
	std::vector<std::string> matches;
	for (const std::string &feature : p_features) {
		const std::string candidate = p_key + "." + feature;
		if (p_has_setting(candidate)) {
			matches.push_back(candidate);
		}
	}
	return matches;
}

} // namespace amplitude_godot::editor_model
