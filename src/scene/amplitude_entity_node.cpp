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

#include "scene/amplitude_entity_node.h"

#include "runtime/node_entity_registry.h"
#include "scene/scene_transforms.h"

#include <godot_cpp/classes/engine.hpp>

using namespace godot;

namespace {
/// Events started through Amplitude.trigger_event on this entity (or by event nodes below it) cannot outlive it: an
/// SDK event instance keeps using its entity.
void cancel_entity_events(const EntityCore &p_core) {
	if (p_core.valid() && amEngine != nullptr) {
		amEngine->CancelEvents(p_core.sdk());
	}
}
} // namespace
using amplitude_godot::AmplitudeService;

AMPLITUDE_OBSTRUCTION_DEFINE(AmplitudeEntity2D)

void AmplitudeEntity2D::apply_obstruction() {
	_core.set_obstruction(static_cast<amplitude_godot::spatial::ObstructionMode>(static_cast<int>(_obstruction_mode)), _obstruction_mask);
}

void AmplitudeEntity2D::_bind_methods() {
	AMPLITUDE_OBSTRUCTION_BIND(AmplitudeEntity2D, PROPERTY_HINT_LAYERS_2D_PHYSICS)

	ClassDB::bind_method(D_METHOD("_get_spatial_state_for_tests"), &AmplitudeEntity2D::get_spatial_state_for_tests);
	ClassDB::bind_method(D_METHOD("set_directivity", "directivity"), &AmplitudeEntity2D::set_directivity);
	ClassDB::bind_method(D_METHOD("get_directivity"), &AmplitudeEntity2D::get_directivity);
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "directivity", PROPERTY_HINT_RANGE, "0,1,0.01"), "set_directivity", "get_directivity");

	ClassDB::bind_method(D_METHOD("set_directivity_sharpness", "sharpness"), &AmplitudeEntity2D::set_directivity_sharpness);
	ClassDB::bind_method(D_METHOD("get_directivity_sharpness"), &AmplitudeEntity2D::get_directivity_sharpness);
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "directivity_sharpness", PROPERTY_HINT_RANGE, "1,16,0.1,or_greater"), "set_directivity_sharpness", "get_directivity_sharpness");

	ClassDB::bind_method(D_METHOD("set_depth", "depth"), &AmplitudeEntity2D::set_depth);
	ClassDB::bind_method(D_METHOD("get_depth"), &AmplitudeEntity2D::get_depth);
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "depth", PROPERTY_HINT_NONE), "set_depth", "get_depth");
}

void AmplitudeEntity2D::_notification(int p_what) {
	switch (p_what) {
		case NOTIFICATION_ENTER_TREE: {
			if (Engine::get_singleton()->is_editor_hint() || _registered) {
				return;
			}
			_registered = true;
			set_process(true);
			AmplitudeService::get().register_client(this);
		} break;
		case NOTIFICATION_EXIT_TREE: {
			if (!_registered) {
				return;
			}
			_registered = false;
			AmplitudeService::get().unregister_client(this);
			// Voices still playing on the entity keep its slot (orphan record) until they are done.
			cancel_entity_events(_core);
			AmplitudeService::get().node_entities().hand_off(_core, false);
		} break;
		case NOTIFICATION_PROCESS: {
			if (_core.valid()) {
				_core.push_transform_2d(get_global_transform(), _depth, amplitude_godot::scene_units_per_meter());
			}
		} break;
	}
}

void AmplitudeEntity2D::on_engine_started() {
	_core.set_directivity(_directivity, _sharpness);
	_core.create(static_cast<uint64_t>(get_instance_id()));
	if (_core.valid()) {
		_core.push_transform_2d(get_global_transform(), _depth, amplitude_godot::scene_units_per_meter());
	}
}

void AmplitudeEntity2D::on_engine_stopping() {
	cancel_entity_events(_core);
	_core.release();
}

void AmplitudeEntity2D::set_directivity(float directivity) {
	_directivity = CLAMP(directivity, 0.0f, 1.0f);
	_core.set_directivity(_directivity, _sharpness);
}

float AmplitudeEntity2D::get_directivity() const {
	return _directivity;
}

void AmplitudeEntity2D::set_directivity_sharpness(float sharpness) {
	_sharpness = MAX(sharpness, 1.0f);
	_core.set_directivity(_directivity, _sharpness);
}

float AmplitudeEntity2D::get_directivity_sharpness() const {
	return _sharpness;
}

void AmplitudeEntity2D::set_depth(float depth) {
	_depth = depth;
}

float AmplitudeEntity2D::get_depth() const {
	return _depth;
}

AMPLITUDE_OBSTRUCTION_DEFINE(AmplitudeEntity3D)

void AmplitudeEntity3D::apply_obstruction() {
	_core.set_obstruction(static_cast<amplitude_godot::spatial::ObstructionMode>(static_cast<int>(_obstruction_mode)), _obstruction_mask);
}

void AmplitudeEntity3D::_bind_methods() {
	AMPLITUDE_OBSTRUCTION_BIND(AmplitudeEntity3D, PROPERTY_HINT_LAYERS_3D_PHYSICS)

	ClassDB::bind_method(D_METHOD("_get_spatial_state_for_tests"), &AmplitudeEntity3D::get_spatial_state_for_tests);
	ClassDB::bind_method(D_METHOD("set_directivity", "directivity"), &AmplitudeEntity3D::set_directivity);
	ClassDB::bind_method(D_METHOD("get_directivity"), &AmplitudeEntity3D::get_directivity);
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "directivity", PROPERTY_HINT_RANGE, "0,1,0.01"), "set_directivity", "get_directivity");

	ClassDB::bind_method(D_METHOD("set_directivity_sharpness", "sharpness"), &AmplitudeEntity3D::set_directivity_sharpness);
	ClassDB::bind_method(D_METHOD("get_directivity_sharpness"), &AmplitudeEntity3D::get_directivity_sharpness);
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "directivity_sharpness", PROPERTY_HINT_RANGE, "1,16,0.1,or_greater"), "set_directivity_sharpness", "get_directivity_sharpness");
}

void AmplitudeEntity3D::_notification(int p_what) {
	switch (p_what) {
		case NOTIFICATION_ENTER_TREE: {
			if (Engine::get_singleton()->is_editor_hint() || _registered) {
				return;
			}
			_registered = true;
			set_process(true);
			AmplitudeService::get().register_client(this);
		} break;
		case NOTIFICATION_EXIT_TREE: {
			if (!_registered) {
				return;
			}
			_registered = false;
			AmplitudeService::get().unregister_client(this);
			// Voices still playing on the entity keep its slot (orphan record) until they are done.
			cancel_entity_events(_core);
			AmplitudeService::get().node_entities().hand_off(_core, false);
		} break;
		case NOTIFICATION_PROCESS: {
			if (_core.valid()) {
				_core.push_transform_3d(get_global_transform(), amplitude_godot::scene_units_per_meter());
			}
		} break;
	}
}

void AmplitudeEntity3D::on_engine_started() {
	_core.set_directivity(_directivity, _sharpness);
	_core.create(static_cast<uint64_t>(get_instance_id()));
	if (_core.valid()) {
		_core.push_transform_3d(get_global_transform(), amplitude_godot::scene_units_per_meter());
	}
}

void AmplitudeEntity3D::on_engine_stopping() {
	cancel_entity_events(_core);
	_core.release();
}

void AmplitudeEntity3D::set_directivity(float directivity) {
	_directivity = CLAMP(directivity, 0.0f, 1.0f);
	_core.set_directivity(_directivity, _sharpness);
}

float AmplitudeEntity3D::get_directivity() const {
	return _directivity;
}

void AmplitudeEntity3D::set_directivity_sharpness(float sharpness) {
	_sharpness = MAX(sharpness, 1.0f);
	_core.set_directivity(_directivity, _sharpness);
}

float AmplitudeEntity3D::get_directivity_sharpness() const {
	return _sharpness;
}
