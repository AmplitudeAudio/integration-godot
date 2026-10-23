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

#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/packed_string_array.hpp>
#include <godot_cpp/variant/typed_array.hpp>

namespace amplitude_godot::editor {

/// A scriptable view of a ProjectIndex loaded from a sources folder (editor builds only).
class AmplitudeProjectIndex : public godot::RefCounted {
	GDCLASS(AmplitudeProjectIndex, godot::RefCounted)

public:
	/// OK even when the folder is missing: the index is then empty.
	godot::Error load(const godot::String &p_sources_path);
	godot::TypedArray<godot::Dictionary> get_objects(const godot::String &p_kind) const;
	godot::TypedArray<godot::Dictionary> get_switch_states(int64_t p_switch_id) const;
	godot::Dictionary get_attenuation(int64_t p_sound_object_id) const;
	godot::PackedStringArray get_errors() const;

protected:
	static void _bind_methods();

private:
	editor_model::ProjectIndex index_;
};

} // namespace amplitude_godot::editor
