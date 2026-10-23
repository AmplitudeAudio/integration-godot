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

#include "editor/amplitude_project_index.h"

#include "editor/project_index_loader.h"

#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/core/error_macros.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

#include <optional>

using namespace godot;

namespace amplitude_godot::editor {

namespace {

std::optional<editor_model::ObjectKind> kind_from_name(const String &p_name) {
	using editor_model::ObjectKind;
	if (p_name == "sound") return ObjectKind::Sound;
	if (p_name == "collection") return ObjectKind::Collection;
	if (p_name == "switch_container") return ObjectKind::SwitchContainer;
	if (p_name == "event") return ObjectKind::Event;
	if (p_name == "rtpc") return ObjectKind::Rtpc;
	if (p_name == "switch") return ObjectKind::Switch;
	if (p_name == "soundbank") return ObjectKind::SoundBank;
	if (p_name == "effect") return ObjectKind::Effect;
	if (p_name == "attenuator") return ObjectKind::Attenuator;
	if (p_name == "bus") return ObjectKind::Bus;
	return std::nullopt;
}

PackedFloat32Array to_packed(const std::vector<float> &p_values) {
	PackedFloat32Array result;
	for (const float value : p_values) {
		result.push_back(value);
	}
	return result;
}

} // namespace

void AmplitudeProjectIndex::_bind_methods() {
	ClassDB::bind_method(D_METHOD("load", "sources_path"), &AmplitudeProjectIndex::load);
	ClassDB::bind_method(D_METHOD("get_objects", "kind"), &AmplitudeProjectIndex::get_objects);
	ClassDB::bind_method(D_METHOD("get_switch_states", "switch_id"), &AmplitudeProjectIndex::get_switch_states);
	ClassDB::bind_method(D_METHOD("get_attenuation", "sound_object_id"), &AmplitudeProjectIndex::get_attenuation);
	ClassDB::bind_method(D_METHOD("get_errors"), &AmplitudeProjectIndex::get_errors);
}

Error AmplitudeProjectIndex::load(const String &p_sources_path) {
	index_ = load_project_index(p_sources_path);
	return OK;
}

TypedArray<Dictionary> AmplitudeProjectIndex::get_objects(const String &p_kind) const {
	TypedArray<Dictionary> result;
	const std::optional<editor_model::ObjectKind> kind = kind_from_name(p_kind);
	if (!kind.has_value()) {
		UtilityFunctions::push_error(String("[Amplitude] unknown object kind '") + p_kind + "'.");
		return result;
	}
	for (const editor_model::ObjectInfo &info : index_.objects(*kind)) {
		Dictionary entry;
		entry["id"] = static_cast<int64_t>(info.id);
		entry["name"] = String::utf8(info.name.c_str());
		entry["path"] = String::utf8(info.relative_path.c_str());
		entry["bank_file"] = String::utf8(info.bank_file.c_str());
		result.push_back(entry);
	}
	return result;
}

TypedArray<Dictionary> AmplitudeProjectIndex::get_switch_states(int64_t p_switch_id) const {
	TypedArray<Dictionary> result;
	for (const editor_model::SwitchState &state : index_.switch_states(static_cast<uint64_t>(p_switch_id))) {
		Dictionary entry;
		entry["id"] = static_cast<int64_t>(state.id);
		entry["name"] = String::utf8(state.name.c_str());
		result.push_back(entry);
	}
	return result;
}

Dictionary AmplitudeProjectIndex::get_attenuation(int64_t p_sound_object_id) const {
	Dictionary result;
	const std::optional<editor_model::AttenuationShape> shape = index_.attenuation_for(static_cast<uint64_t>(p_sound_object_id));
	if (shape.has_value()) {
		result["kind"] = static_cast<int64_t>(shape->kind);
		result["inner"] = to_packed(shape->inner);
		result["outer"] = to_packed(shape->outer);
	}
	return result;
}

PackedStringArray AmplitudeProjectIndex::get_errors() const {
	PackedStringArray result;
	for (const std::string &error : index_.errors()) {
		result.push_back(String::utf8(error.c_str()));
	}
	return result;
}

} // namespace amplitude_godot::editor
