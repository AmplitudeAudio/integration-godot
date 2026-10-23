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

#include "core/amplitude_config.h"

namespace amplitude_godot {

std::string package_path_for(const AmplitudeConfig &config) {
	std::string path = config.build_path;
	while (!path.empty() && path.back() == '/') {
		path.pop_back();
	}
	return path + ".ampk";
}

std::string plugin_library_name(const std::string &name, bool debug) {
	return debug ? name + "_d" : name;
}

std::vector<std::string> exported_plugin_search_dirs(const std::string &p_res_path, const std::vector<std::string> &p_default_dirs) {
	static const std::string prefix = "res://";
	if (p_res_path.compare(0, prefix.size(), prefix) != 0) {
		return {};
	}
	std::string relative = p_res_path.substr(prefix.size());
	while (!relative.empty() && relative.back() == '/') {
		relative.pop_back();
	}
	if (relative.empty()) {
		return {};
	}
	size_t start = 0;
	while (start <= relative.size()) {
		size_t end = relative.find('/', start);
		if (end == std::string::npos) {
			end = relative.size();
		}
		if (relative.compare(start, end - start, "..") == 0) {
			return {};
		}
		start = end + 1;
	}

	std::vector<std::string> result;
	result.reserve(p_default_dirs.size());
	for (const std::string &dir : p_default_dirs) {
		std::string base = dir;
		while (!base.empty() && base.back() == '/') {
			base.pop_back();
		}
		result.push_back(base + "/" + relative);
	}
	return result;
}

} // namespace amplitude_godot
