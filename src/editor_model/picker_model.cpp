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

#include "editor_model/picker_model.h"

#include <algorithm>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "editor_model/project_index.h"

namespace amplitude_godot::editor_model {

namespace {

constexpr std::string_view kCollectionPrefix = "[Collection] ";
constexpr std::string_view kSwitchContainerPrefix = "[SwitchContainer] ";

struct RefClassName {
	std::string_view class_name;
	RefKind kind;
};

constexpr RefClassName ref_class_names[] = {
	{ "AmplitudeSoundObjectRef", RefKind::SoundObject },
	{ "AmplitudeEventRef", RefKind::Event },
	{ "AmplitudeEffectRef", RefKind::Effect },
	{ "AmplitudeRtpcRef", RefKind::Rtpc },
	{ "AmplitudeSwitchRef", RefKind::Switch },
	{ "AmplitudeBusRef", RefKind::Bus },
	{ "AmplitudeSoundBankRef", RefKind::SoundBank },
};

ObjectKind object_kind_for(RefKind p_kind) {
	switch (p_kind) {
		case RefKind::SoundObject:
			return ObjectKind::Sound;
		case RefKind::Event:
			return ObjectKind::Event;
		case RefKind::Effect:
			return ObjectKind::Effect;
		case RefKind::Rtpc:
			return ObjectKind::Rtpc;
		case RefKind::Switch:
			return ObjectKind::Switch;
		case RefKind::Bus:
			return ObjectKind::Bus;
		case RefKind::SoundBank:
			return ObjectKind::SoundBank;
	}
	return ObjectKind::Sound;
}

void append_objects(std::vector<PickerEntry> &r_entries, const ProjectIndex &p_index, ObjectKind p_kind, std::string_view p_prefix) {
	for (const ObjectInfo &object : p_index.objects(p_kind)) {
		PickerEntry entry;
		entry.id = object.id;
		entry.label = std::string(p_prefix) + object.name;
		entry.tooltip = object.relative_path;
		entry.name = object.name;
		entry.bank_file = object.bank_file;
		r_entries.push_back(std::move(entry));
	}
}

char to_ascii_lower(char p_char) {
	return p_char >= 'A' && p_char <= 'Z' ? static_cast<char>(p_char + 32) : p_char;
}

bool contains_ascii_insensitive(std::string_view p_text, std::string_view p_needle) {
	const auto found = std::search(p_text.begin(), p_text.end(), p_needle.begin(), p_needle.end(), [](char p_a, char p_b) {
		return to_ascii_lower(p_a) == to_ascii_lower(p_b);
	});
	return found != p_text.end() || p_needle.empty();
}

} // namespace

std::optional<RefKind> ref_kind_for_class(std::string_view p_class_name) {
	for (const RefClassName &entry : ref_class_names) {
		if (entry.class_name == p_class_name) {
			return entry.kind;
		}
	}
	return std::nullopt;
}

std::vector<PickerEntry> picker_entries(const ProjectIndex &p_index, RefKind p_kind) {
	std::vector<PickerEntry> entries;
	if (p_kind == RefKind::SoundObject) {
		append_objects(entries, p_index, ObjectKind::Sound, std::string_view());
		append_objects(entries, p_index, ObjectKind::Collection, kCollectionPrefix);
		append_objects(entries, p_index, ObjectKind::SwitchContainer, kSwitchContainerPrefix);
		return entries;
	}

	append_objects(entries, p_index, object_kind_for(p_kind), std::string_view());
	return entries;
}

std::vector<PickerEntry> switch_state_entries(const ProjectIndex &p_index, uint64_t p_switch_id) {
	std::vector<PickerEntry> entries;
	for (const SwitchState &state : p_index.switch_states(p_switch_id)) {
		PickerEntry entry;
		entry.id = state.id;
		entry.label = state.name;
		entry.name = state.name;
		entries.push_back(std::move(entry));
	}
	return entries;
}

std::string display_label(const std::vector<PickerEntry> &p_entries, uint64_t p_id, std::string_view p_bank_file) {
	if (p_id != 0) {
		for (const PickerEntry &entry : p_entries) {
			if (entry.id == p_id) {
				return entry.label;
			}
		}
		return "<missing: " + std::to_string(p_id) + ">";
	}

	if (p_bank_file.empty()) {
		return "";
	}

	for (const PickerEntry &entry : p_entries) {
		if (entry.bank_file == p_bank_file) {
			return entry.label;
		}
	}
	return "<missing: " + std::string(p_bank_file) + ">";
}

std::string state_display_label(const ProjectIndex &p_index, uint64_t p_switch_id, uint64_t p_state_id) {
	if (p_state_id == 0) {
		return "";
	}

	if (p_switch_id == 0) {
		return "ID: " + std::to_string(p_state_id);
	}

	for (const SwitchState &state : p_index.switch_states(p_switch_id)) {
		if (state.id == p_state_id) {
			return state.name;
		}
	}
	return "<missing: " + std::to_string(p_state_id) + ">";
}

uint64_t state_after_switch_change(const ProjectIndex &p_index, uint64_t p_new_switch_id, uint64_t p_state_id) {
	for (const SwitchState &state : p_index.switch_states(p_new_switch_id)) {
		if (state.id == p_state_id) {
			return p_state_id;
		}
	}
	return 0;
}

std::vector<size_t> filter_entries(const std::vector<PickerEntry> &p_entries, std::string_view p_filter) {
	std::vector<size_t> matches;
	for (size_t i = 0; i < p_entries.size(); ++i) {
		if (contains_ascii_insensitive(p_entries[i].label, p_filter)) {
			matches.push_back(i);
		}
	}
	return matches;
}

} // namespace amplitude_godot::editor_model
