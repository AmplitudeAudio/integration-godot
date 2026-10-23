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

#include "editor/project_index_loader.h"

#include <godot_cpp/classes/dir_access.hpp>
#include <godot_cpp/classes/file_access.hpp>

using namespace godot;

namespace amplitude_godot::editor {

namespace {

void walk(const String &p_root, const String &p_relative, std::vector<String> &r_files) {
	const String directory = p_relative.is_empty() ? p_root : p_root.path_join(p_relative);
	Ref<DirAccess> access = DirAccess::open(directory);
	if (access.is_null()) {
		return;
	}

	const PackedStringArray files = access->get_files();
	for (int64_t i = 0; i < files.size(); ++i) {
		if (files[i].get_extension().to_lower() == "json") {
			r_files.push_back(p_relative.is_empty() ? files[i] : p_relative.path_join(files[i]));
		}
	}

	const PackedStringArray directories = access->get_directories();
	for (int64_t i = 0; i < directories.size(); ++i) {
		if (directories[i].begins_with(".")) {
			continue;
		}
		walk(p_root, p_relative.is_empty() ? directories[i] : p_relative.path_join(directories[i]), r_files);
	}
}

} // namespace

std::vector<String> list_source_files(const String &p_sources_path) {
	std::vector<String> files;
	if (p_sources_path.is_empty() || !DirAccess::dir_exists_absolute(p_sources_path)) {
		return files;
	}
	walk(p_sources_path, String(), files);
	return files;
}

editor_model::ProjectIndex load_project_index(const String &p_sources_path) {
	std::vector<editor_model::SourceDocument> documents;
	for (const String &relative : list_source_files(p_sources_path)) {
		editor_model::SourceDocument document;
		document.relative_path = relative.utf8().get_data();
		document.text = FileAccess::get_file_as_string(p_sources_path.path_join(relative)).utf8().get_data();
		documents.push_back(std::move(document));
	}
	return editor_model::ProjectIndex::build(documents);
}

} // namespace amplitude_godot::editor
