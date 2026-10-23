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

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "editor_model/project_index.h"

namespace amplitude_godot::editor_model {

enum class RefKind { SoundObject,
					 Event,
					 Effect,
					 Rtpc,
					 Switch,
					 Bus,
					 SoundBank };

/// One row of a reference picker.
struct PickerEntry {
	uint64_t id = 0;
	std::string label;
	std::string tooltip;
	std::string name;
	std::string bank_file;
};

inline constexpr const char *kEmptyIndexHint = "Set amplitude_audio/project/sources_path to browse";

/// The kind of reference for a ref class name such as "AmplitudeSoundObjectRef"; nullopt for any other name.
std::optional<RefKind> ref_kind_for_class(std::string_view p_class_name);

/// The entries a picker for one reference kind lists, in display order.
std::vector<PickerEntry> picker_entries(const ProjectIndex &p_index, RefKind p_kind);

/// The states of a switch, as picker entries, in file order.
std::vector<PickerEntry> switch_state_entries(const ProjectIndex &p_index, uint64_t p_switch_id);

/// The text a picker shows for a stored id (and bank file, for sound banks).
std::string display_label(const std::vector<PickerEntry> &p_entries, uint64_t p_id, std::string_view p_bank_file = {});

/// The text the state picker shows for a stored state of a switch.
std::string state_display_label(const ProjectIndex &p_index, uint64_t p_switch_id, uint64_t p_state_id);

/// The state to keep when the switch changes: the same id if the new switch has it, else 0.
uint64_t state_after_switch_change(const ProjectIndex &p_index, uint64_t p_new_switch_id, uint64_t p_state_id);

/// The indices of the entries whose label contains the filter, ASCII case-insensitively, in order.
std::vector<size_t> filter_entries(const std::vector<PickerEntry> &p_entries, std::string_view p_filter);

} // namespace amplitude_godot::editor_model
