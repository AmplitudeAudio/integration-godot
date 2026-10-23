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

#include "editor/attenuation_dictionary.h"

#include "editor/amplitude_project_watcher.h"

#include <godot_cpp/variant/packed_float32_array.hpp>

using namespace godot;

namespace amplitude_godot::editor {

namespace {

PackedFloat32Array to_packed(const std::vector<float> &p_values) {
	PackedFloat32Array result;
	for (const float value : p_values) {
		result.push_back(value);
	}
	return result;
}

std::vector<float> from_packed(const PackedFloat32Array &p_values) {
	std::vector<float> result;
	result.reserve(static_cast<size_t>(p_values.size()));
	for (int64_t i = 0; i < p_values.size(); ++i) {
		result.push_back(p_values[i]);
	}
	return result;
}

} // namespace

Dictionary attenuation_to_dictionary(const editor_model::AttenuationShape &p_shape) {
	Dictionary result;
	result["kind"] = static_cast<int64_t>(p_shape.kind);
	result["inner"] = to_packed(p_shape.inner);
	result["outer"] = to_packed(p_shape.outer);
	return result;
}

std::optional<editor_model::AttenuationShape> attenuation_from_dictionary(const Dictionary &p_dictionary) {
	if (!p_dictionary.has("kind") || !p_dictionary.has("inner") || !p_dictionary.has("outer")) {
		return std::nullopt;
	}
	const Variant kind = p_dictionary["kind"];
	const Variant inner = p_dictionary["inner"];
	const Variant outer = p_dictionary["outer"];
	if (kind.get_type() != Variant::INT || inner.get_type() != Variant::PACKED_FLOAT32_ARRAY || outer.get_type() != Variant::PACKED_FLOAT32_ARRAY) {
		return std::nullopt;
	}
	const int64_t kind_value = kind;
	if (kind_value < static_cast<int64_t>(editor_model::AttenuationKind::Sphere) || kind_value > static_cast<int64_t>(editor_model::AttenuationKind::Cone)) {
		return std::nullopt;
	}
	editor_model::AttenuationShape shape;
	shape.kind = static_cast<editor_model::AttenuationKind>(kind_value);
	shape.inner = from_packed(inner);
	shape.outer = from_packed(outer);
	return shape;
}

std::optional<editor_model::AttenuationShape> attenuation_for_sound(const Ref<AmplitudeSoundObjectRef> &p_sound) {
	AmplitudeProjectWatcher *watcher = AmplitudeProjectWatcher::get_singleton();
	if (p_sound.is_null() || p_sound->get_id() == 0 || watcher == nullptr) {
		return std::nullopt;
	}
	return watcher->index().attenuation_for(static_cast<uint64_t>(p_sound->get_id()));
}

} // namespace amplitude_godot::editor
