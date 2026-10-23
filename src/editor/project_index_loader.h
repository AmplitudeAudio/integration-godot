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

#include "editor_model/project_index.h"

#include <godot_cpp/variant/string.hpp>

#include <string>
#include <vector>

namespace amplitude_godot::editor {

/// The '/'-separated paths (relative to p_sources_path) of every *.json file under the folder, hidden folders skipped.
/// A missing or empty folder gives an empty list. Folders nested deeper than 32 levels are skipped (a symlink cycle
/// would never end); when p_errors is given, one "<folder>: folder nesting deeper than 32 levels skipped" is appended.
std::vector<godot::String> list_source_files(const godot::String &p_sources_path, std::vector<std::string> *r_errors = nullptr);

/// Reads every *.json under p_sources_path (res:// or absolute) into a ProjectIndex.
/// A missing or empty path gives an empty index and no error.
editor_model::ProjectIndex load_project_index(const godot::String &p_sources_path);

} // namespace amplitude_godot::editor
