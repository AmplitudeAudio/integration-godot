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

#include "types/amplitude_refs.h"

#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/variant/callable.hpp>
#include <godot_cpp/variant/packed_string_array.hpp>
#include <godot_cpp/variant/string.hpp>

namespace amplitude_godot {

/// An emitter or event on an ancestor AmplitudeEntity uses that entity's obstruction settings.
inline constexpr const char *kObstructionAncestorWarning = "obstruction_mode is ignored: this node plays on its ancestor AmplitudeEntity; set it there";

/// An emitter with an instance mode plays on an entity: POSITION and NONE spatialization ignore the instances.
inline constexpr const char *kInstancingSpatializationWarning = "instance_mode is ignored: instancing needs spatialization Auto or Entity";

} // namespace amplitude_godot

namespace godot {

/// A reference with neither an id nor a name cannot resolve to anything.
inline bool is_empty_asset_ref(const Ref<AmplitudeRef> &p_ref) {
	return p_ref.is_null() || (p_ref->get_id() == 0 && p_ref->get_name().is_empty());
}

/// Swaps the reference stored by a node and keeps the node's editor warnings in sync with the reference's own
/// edits (the resource emits "changed" when its id, name or file is set). Call it from the property setter.
template <typename Owner, typename RefT>
void assign_ref_and_watch(Owner *p_owner, Ref<RefT> &r_slot, const Ref<RefT> &p_value) {
	const Callable on_changed(p_owner, "update_configuration_warnings");
	if (r_slot.is_valid() && r_slot->is_connected("changed", on_changed)) {
		r_slot->disconnect("changed", on_changed);
	}
	r_slot = p_value;
	if (r_slot.is_valid() && !r_slot->is_connected("changed", on_changed)) {
		r_slot->connect("changed", on_changed);
	}
	p_owner->update_configuration_warnings();
}

/// Editor warnings of the emitter and event nodes (an asset reference to play).
inline PackedStringArray asset_ref_warnings(const Ref<AmplitudeRef> &p_ref, const String &p_what) {
	PackedStringArray warnings;
	if (p_ref.is_null()) {
		warnings.push_back(String("No ") + p_what + " is assigned: the node has nothing to run.");
	} else if (is_empty_asset_ref(p_ref)) {
		warnings.push_back(String("The ") + p_what + " reference is empty: set its id or its name.");
	}
	return warnings;
}

} // namespace godot
