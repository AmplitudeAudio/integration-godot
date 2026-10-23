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

#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace amplitude_godot::editor_model {

enum class ExportPlatform { Windows, Linux, MacOS, Android, IOS, Other };

/// Maps an export's feature tags to its platform ("windows", "linuxbsd" / "linux", "macos", "android", "ios").
ExportPlatform platform_from_features(const std::vector<std::string> &p_features);

/// Resolves the ampk executable: the configured path (no fallback when it is missing), then $AM_SDK_PATH/bin, then each
/// PATH entry. Mirrors Flax AmpkTool.Resolve.
std::optional<std::string> resolve_ampk_tool(const std::string &p_configured,
		const std::function<std::optional<std::string>(const std::string &)> &p_getenv,
		const std::function<bool(const std::string &)> &p_exists, bool p_windows);

/// The ampk argument vector: {"-q", "-c", c, "-s", s, project (trailing slashes trimmed), output}.
std::vector<std::string> ampk_argv(const std::string &p_project_dir, const std::string &p_output_file, int p_compression, int p_block_size_kb);

/// The on-disk file name the SDK's Engine::LoadPlugin looks for (dylib's decorations: prefix + name + suffix).
std::string plugin_library_file(const std::string &p_name, ExportPlatform p_platform, bool p_debug);

/// True for a "res://" folder that is not "res://" itself and has no ".." segment.
bool is_res_folder(const std::string &p_path);

/// True for files the export must not ship as project files: the build folder's contents, the sources folder's
/// contents, and the build folder's ".ampk" package.
bool should_skip_export_file(const std::string &p_path, const std::string &p_build_path, const std::string &p_sources_path);

/// The first "key.feature" (in feature order) that exists, else the key itself.
std::string pick_override(const std::string &p_key, const std::vector<std::string> &p_features, const std::function<bool(const std::string &)> &p_has_setting);

/// Every "key.feature" (in feature order) that exists; empty when none does.
std::vector<std::string> matching_overrides(const std::string &p_key, const std::vector<std::string> &p_features, const std::function<bool(const std::string &)> &p_has_setting);

/// Asset folders the ampk tool needs to exist.
inline const std::vector<std::string> kAmpkRequiredFolders = { "attenuators", "collections", "effects", "events", "pipelines", "rtpc", "soundbanks", "sounds", "switch_containers", "switches", "environments" };

} // namespace amplitude_godot::editor_model
