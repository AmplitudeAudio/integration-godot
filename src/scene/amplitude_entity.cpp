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

#include "scene/amplitude_entity.h"

#include "scene/scene_transforms.h"

#include <godot_cpp/classes/engine.hpp>

using namespace godot;
using namespace SparkyStudios::Audio::Amplitude;
using amplitude_godot::AmplitudeService;

void AmplitudeEntity2D::_bind_methods() {
	ClassDB::bind_method(D_METHOD("set_has_position", "has_position"), &AmplitudeEntity2D::set_has_position);
	ClassDB::bind_method(D_METHOD("has_position"), &AmplitudeEntity2D::has_position);
	ADD_PROPERTY(PropertyInfo(Variant::BOOL, "has_position", PROPERTY_HINT_NONE), "set_has_position", "has_position");
}

void AmplitudeEntity2D::_enter_tree() {
	if (Engine::get_singleton()->is_editor_hint() || _registered) {
		return;
	}
	_registered = true;
	AmplitudeService::get().register_client(this);
}

void AmplitudeEntity2D::_exit_tree() {
	if (!_registered) {
		return;
	}
	_registered = false;
	AmplitudeService::get().unregister_client(this);
	on_engine_stopping();
}

void AmplitudeEntity2D::_process(double delta) {
	if (!_has_position || !_entity.Valid()) {
		return;
	}
	const auto xform = get_global_transform();
	_entity.SetLocation(amplitude_godot::scene_position(xform));
	_entity.SetOrientation(amplitude_godot::scene_orientation(xform));
}

void AmplitudeEntity2D::on_engine_started() {
	_entity = amEngine->AddEntity(static_cast<AmEntityID>(get_instance_id()));
	_process(0.0);
}

void AmplitudeEntity2D::on_engine_stopping() {
	if (_entity.Valid()) {
		amEngine->RemoveEntity(_entity.GetId());
		_entity.Clear();
	}
}

void AmplitudeEntity2D::set_has_position(bool has_position) {
	_has_position = has_position;
}

bool AmplitudeEntity2D::has_position() const {
	return _has_position;
}

void AmplitudeEntity3D::_bind_methods() {
	ClassDB::bind_method(D_METHOD("set_has_position", "has_position"), &AmplitudeEntity3D::set_has_position);
	ClassDB::bind_method(D_METHOD("has_position"), &AmplitudeEntity3D::has_position);
	ADD_PROPERTY(PropertyInfo(Variant::BOOL, "has_position", PROPERTY_HINT_NONE), "set_has_position", "has_position");
}

void AmplitudeEntity3D::_enter_tree() {
	if (Engine::get_singleton()->is_editor_hint() || _registered) {
		return;
	}
	_registered = true;
	AmplitudeService::get().register_client(this);
}

void AmplitudeEntity3D::_exit_tree() {
	if (!_registered) {
		return;
	}
	_registered = false;
	AmplitudeService::get().unregister_client(this);
	on_engine_stopping();
}

void AmplitudeEntity3D::_process(double delta) {
	if (!_has_position || !_entity.Valid()) {
		return;
	}
	const auto xform = get_global_transform();
	_entity.SetLocation(amplitude_godot::scene_position(xform));
	_entity.SetOrientation(amplitude_godot::scene_orientation(xform));
}

void AmplitudeEntity3D::on_engine_started() {
	_entity = amEngine->AddEntity(static_cast<AmEntityID>(get_instance_id()));
	_process(0.0);
}

void AmplitudeEntity3D::on_engine_stopping() {
	if (_entity.Valid()) {
		amEngine->RemoveEntity(_entity.GetId());
		_entity.Clear();
	}
}

void AmplitudeEntity3D::set_has_position(bool has_position) {
	_has_position = has_position;
}

bool AmplitudeEntity3D::has_position() const {
	return _has_position;
}
