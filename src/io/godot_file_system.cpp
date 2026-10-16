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

#include "godot_file_system.h"

#include "godot_file.h"
#include "string_utils.h"

#include <godot_cpp/classes/dir_access.hpp>
#include <godot_cpp/classes/file_access.hpp>

using namespace SparkyStudios::Audio::Amplitude;

namespace godot {
namespace {
bool is_godot_absolute(const String &p_path) {
	return p_path.begins_with("res://") || p_path.begins_with("user://");
}
} // namespace

void GodotFileSystem::SetBasePath(const AmOsString &basePath) {
	_base_path = basePath;
}

const AmOsString &GodotFileSystem::GetBasePath() const {
	return _base_path;
}

AmOsString GodotFileSystem::ResolvePath(const AmOsString &path) const {
	const String p = from_os_string(path);
	if (is_godot_absolute(p) || _base_path.empty()) {
		return path;
	}
	return to_os_string(from_os_string(_base_path).trim_suffix("/") + "/" + p.trim_prefix("/"));
}

bool GodotFileSystem::Exists(const AmOsString &path) const {
	const String resolved = from_os_string(ResolvePath(path));
	return FileAccess::file_exists(resolved) || DirAccess::dir_exists_absolute(resolved);
}

bool GodotFileSystem::IsDirectory(const AmOsString &path) const {
	return DirAccess::dir_exists_absolute(from_os_string(ResolvePath(path)));
}

AmOsString GodotFileSystem::Join(const std::vector<AmOsString> &parts) const {
	String joined;
	for (const AmOsString &part : parts) {
		const String segment = from_os_string(part);
		if (segment.is_empty()) {
			continue;
		}
		if (joined.is_empty()) {
			joined = segment;
		} else {
			joined = joined.trim_suffix("/") + "/" + segment.trim_prefix("/");
		}
	}
	return to_os_string(joined);
}

std::shared_ptr<File> GodotFileSystem::OpenFile(const AmOsString &path, eFileOpenMode mode) const {
	return std::make_shared<GodotFile>(from_os_string(ResolvePath(path)), mode);
}

void GodotFileSystem::StartOpenFileSystem() {
	// Nothing to mount: Godot's file system is always available.
}

bool GodotFileSystem::TryFinalizeOpenFileSystem() {
	return true;
}

void GodotFileSystem::StartCloseFileSystem() {
}

bool GodotFileSystem::TryFinalizeCloseFileSystem() {
	return true;
}
} // namespace godot
