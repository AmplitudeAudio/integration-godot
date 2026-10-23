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
constexpr const char *kObstructionDefaultAmount = "amplitude_audio/obstruction/default_amount";
constexpr const char *kObstructionMaterialAmounts = "amplitude_audio/obstruction/material_amounts";
constexpr const char *kObstructionGroupAmounts = "amplitude_audio/obstruction/group_amounts";
constexpr const char *kObstructionMaxDistance = "amplitude_audio/obstruction/max_distance";
constexpr const char *kObstructionFullDistance = "amplitude_audio/obstruction/full_obstruction_distance";
constexpr const char *kObstructionRayBudget = "amplitude_audio/obstruction/ray_budget_per_frame";
constexpr const char *kObstructionIndirectRayCount = "amplitude_audio/obstruction/indirect_ray_count";
constexpr const char *kObstructionIndirectRadius = "amplitude_audio/obstruction/indirect_radius";
constexpr const char *kObstructionRandomSeed = "amplitude_audio/obstruction/random_seed";
constexpr const char *kObstructionAttackTime = "amplitude_audio/obstruction/attack_time";
constexpr const char *kObstructionReleaseTime = "amplitude_audio/obstruction/release_time";
constexpr const char *kObstructionCollisionMask = "amplitude_audio/obstruction/collision_mask";
constexpr const char *kObstructionCollisionMask2D = "amplitude_audio/obstruction/collision_mask_2d";
constexpr const char *kObstructionDebugDraw = "amplitude_audio/obstruction/debug_draw";
constexpr const char *kExportPackaging = "amplitude_audio/export/packaging";
constexpr const char *kExportAmpkToolPath = "amplitude_audio/export/ampk_tool_path";
constexpr const char *kExportCompression = "amplitude_audio/export/compression";
constexpr const char *kExportBlockSizeKb = "amplitude_audio/export/block_size_kb";
} // namespace amplitude_godot::settings_keys
