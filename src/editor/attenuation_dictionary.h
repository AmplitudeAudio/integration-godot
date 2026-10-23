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

#include "types/amplitude_refs.h"

#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/variant/dictionary.hpp>

#include <optional>

namespace amplitude_godot::editor {

/// {kind: int, inner: PackedFloat32Array, outer: PackedFloat32Array}, the layout AmplitudeProjectIndex.get_attenuation
/// returns. Values are in metres.
godot::Dictionary attenuation_to_dictionary(const editor_model::AttenuationShape &p_shape);

/// The inverse. nullopt for an empty or malformed dictionary (a missing key, a wrong type or an unknown kind).
std::optional<editor_model::AttenuationShape> attenuation_from_dictionary(const godot::Dictionary &p_dictionary);

/// The attenuation of p_sound in the watched project index. nullopt without a watcher, a sound id or an attenuation.
std::optional<editor_model::AttenuationShape> attenuation_for_sound(const godot::Ref<godot::AmplitudeSoundObjectRef> &p_sound);

} // namespace amplitude_godot::editor
