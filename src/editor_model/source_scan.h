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

namespace amplitude_godot::editor_model {

/// Cheap change signature of the *.json files under p_root_path, used by the editor's once-a-second poll.
/// Stat-only: it reads each file's relative path, full-resolution modification time and size from the
/// directory entry and never opens a file. Same file selection as the project index walk (hidden files
/// and folders skipped, folder symlinks followed, at most 32 folder levels). Never throws; a missing or
/// unreadable root yields the same signature as an empty tree.
/// p_root_path is UTF-8.
std::string source_signature(const std::string &p_root_path);

} // namespace amplitude_godot::editor_model
