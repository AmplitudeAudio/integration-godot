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

namespace amplitude_godot::settings_keys {
constexpr const char *kBuildPath = "amplitude_audio/project/build_path";
constexpr const char *kSourcesPath = "amplitude_audio/project/sources_path";
constexpr const char *kConfigFile = "amplitude_audio/engine/config_file";
constexpr const char *kInitBanks = "amplitude_audio/engine/init_banks";
constexpr const char *kPlugins = "amplitude_audio/engine/plugins";
constexpr const char *kPluginSearchPaths = "amplitude_audio/engine/plugin_search_paths";
constexpr const char *kUnitsPerMeter = "amplitude_audio/engine/units_per_meter";
constexpr const char *kFileSystemTimeoutMs = "amplitude_audio/engine/file_system_timeout_ms";
constexpr const char *kAutostart = "amplitude_audio/runtime/autostart";
constexpr const char *kSuspendOnFocusLoss = "amplitude_audio/runtime/suspend_on_focus_loss";
} // namespace amplitude_godot::settings_keys
