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

#include "scene/amplitude_sound_instance.h"

#include <godot_cpp/classes/canvas_item.hpp>
#include <godot_cpp/classes/engine.hpp>

using namespace godot;

namespace godot {

SoundInstanceCore *get_sound_instance_core(Node *node) {
	if (auto *i3 = Object::cast_to<AmplitudeSoundInstance3D>(node)) {
		return i3->get_instance_core();
	}
	if (auto *i2 = Object::cast_to<AmplitudeSoundInstance2D>(node)) {
		return i2->get_instance_core();
	}
	return nullptr;
}

bool is_sound_instance_eligible(Node *node) {
	if (auto *i3 = Object::cast_to<AmplitudeSoundInstance3D>(node)) {
		return i3->is_inside_tree() && i3->is_visible_in_tree();
	}
	if (auto *i2 = Object::cast_to<AmplitudeSoundInstance2D>(node)) {
		return i2->is_inside_tree() && i2->is_visible_in_tree();
	}
	return false;
}

} // namespace godot

// Both classes share every definition below.
#define AMPLITUDE_SOUND_INSTANCE_DEFINE(Class, p_layers_hint, p_editor_bind, p_on_transform)                                                                                  \
	AMPLITUDE_OBSTRUCTION_DEFINE(Class)                                                                                                        \
	void Class::apply_obstruction() {                                                                                                          \
		_core.set_obstruction(static_cast<amplitude_godot::spatial::ObstructionMode>(static_cast<int>(_obstruction_mode)), _obstruction_mask); \
	}                                                                                                                                          \
	void Class::_bind_methods() {                                                                                                              \
		AMPLITUDE_OBSTRUCTION_BIND(Class, p_layers_hint)                                                                                       \
		p_editor_bind                                                                                                                          \
		ClassDB::bind_method(D_METHOD("set_weight", "weight"), &Class::set_weight);                                                            \
		ClassDB::bind_method(D_METHOD("get_weight"), &Class::get_weight);                                                                      \
		ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "weight", PROPERTY_HINT_RANGE, "0,1,0.01"), "set_weight", "get_weight");                     \
		ClassDB::bind_method(D_METHOD("set_track_orientation", "track"), &Class::set_track_orientation);                                       \
		ClassDB::bind_method(D_METHOD("get_track_orientation"), &Class::get_track_orientation);                                                \
		ADD_PROPERTY(PropertyInfo(Variant::BOOL, "track_orientation"), "set_track_orientation", "get_track_orientation");                      \
		ClassDB::bind_method(D_METHOD("is_bound"), &Class::is_bound);                                                                          \
		ClassDB::bind_method(D_METHOD("get_bound_id"), &Class::get_bound_id);                                                                  \
		ClassDB::bind_method(D_METHOD("_get_spatial_state_for_tests"), &Class::get_spatial_state_for_tests);                                   \
	}                                                                                                                                          \
	void Class::_notification(int p_what) {                                                                                                    \
		switch (p_what) {                                                                                                                      \
			case NOTIFICATION_ENTER_TREE: {                                                                                                    \
				if (Engine::get_singleton()->is_editor_hint()) {                                                                               \
					set_notify_transform(true); /* the editor outline depends on the global scale */                                          \
				}                                                                                                                              \
			} break;                                                                                                                           \
			case NOTIFICATION_TRANSFORM_CHANGED: {                                                                                             \
				p_on_transform                                                                                                                 \
			} break;                                                                                                                           \
			case NOTIFICATION_EXIT_TREE: {                                                                                                     \
				/* The channel may still play (the node was hidden by a reparent or freed): take the instance out. */                          \
				_core.unbind(true);                                                                                                            \
			} break;                                                                                                                           \
			case NOTIFICATION_PROCESS: {                                                                                                       \
				_core.push_transform();                                                                                                        \
			} break;                                                                                                                           \
		}                                                                                                                                      \
	}                                                                                                                                          \
	void Class::set_weight(float weight) {                                                                                                     \
		_core.set_weight(weight);                                                                                                              \
	}                                                                                                                                          \
	float Class::get_weight() const {                                                                                                          \
		return _core.weight();                                                                                                                 \
	}                                                                                                                                          \
	void Class::set_track_orientation(bool track) {                                                                                            \
		_core.set_track_orientation(track);                                                                                                    \
	}                                                                                                                                          \
	bool Class::get_track_orientation() const {                                                                                                \
		return _core.track_orientation();                                                                                                      \
	}                                                                                                                                          \
	bool Class::is_bound() const {                                                                                                             \
		return _core.is_bound();                                                                                                               \
	}                                                                                                                                          \
	int64_t Class::get_bound_id() const {                                                                                                      \
		return _core.bound_id();                                                                                                               \
	}                                                                                                                                          \
	Dictionary Class::get_spatial_state_for_tests() const {                                                                                    \
		return _core.spatial_state();                                                                                                          \
	}

AMPLITUDE_SOUND_INSTANCE_DEFINE(AmplitudeSoundInstance2D, PROPERTY_HINT_LAYERS_2D_PHYSICS, AMPLITUDE_EDITOR_OUTLINE_2D_BIND(AmplitudeSoundInstance2D), AMPLITUDE_EDITOR_OUTLINE_2D_TRANSFORM_REDRAW())
AMPLITUDE_SOUND_INSTANCE_DEFINE(AmplitudeSoundInstance3D, PROPERTY_HINT_LAYERS_3D_PHYSICS, , if (Engine::get_singleton()->is_editor_hint()) { update_gizmos(); })

#ifdef TOOLS_ENABLED
amplitude_godot::editor_outline_2d::Layers AmplitudeSoundInstance2D::_editor_layers() const {
	namespace ol = amplitude_godot::editor_outline_2d;
	namespace em = amplitude_godot::editor_model;
	namespace spatial = amplitude_godot::spatial;
	const float upm = ol::units_per_meter();
	ol::Layers layers;
	ol::add_layer(layers, ol::kInstanceSphere, em::outline_2d(spatial::ZoneShape::sphere({}, ol::kInstanceRadius * upm)));
	ol::add_layer(layers, ol::kInstanceForward, { { { 0.0f, 0.0f }, { ol::kInstanceForwardLength * upm, 0.0f } } });
	return layers;
}

AMPLITUDE_EDITOR_OUTLINE_2D_IMPL(AmplitudeSoundInstance2D)
#endif
