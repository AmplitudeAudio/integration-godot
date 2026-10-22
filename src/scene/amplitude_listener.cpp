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

#include "scene/amplitude_listener.h"

#include "scene/scene_transforms.h"

#include <godot_cpp/classes/engine.hpp>

using namespace godot;
using amplitude_godot::AmplitudeService;

void AmplitudeListener2D::_bind_methods() {
	ClassDB::bind_method(D_METHOD("set_is_default", "is_default"), &AmplitudeListener2D::set_is_default);
	ClassDB::bind_method(D_METHOD("is_default"), &AmplitudeListener2D::is_default);
	ADD_PROPERTY(PropertyInfo(Variant::BOOL, "is_default"), "set_is_default", "is_default");

	ClassDB::bind_method(D_METHOD("set_directivity", "directivity"), &AmplitudeListener2D::set_directivity);
	ClassDB::bind_method(D_METHOD("get_directivity"), &AmplitudeListener2D::get_directivity);
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "directivity", PROPERTY_HINT_RANGE, "0,1,0.01"), "set_directivity", "get_directivity");

	ClassDB::bind_method(D_METHOD("set_directivity_sharpness", "sharpness"), &AmplitudeListener2D::set_directivity_sharpness);
	ClassDB::bind_method(D_METHOD("get_directivity_sharpness"), &AmplitudeListener2D::get_directivity_sharpness);
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "directivity_sharpness", PROPERTY_HINT_RANGE, "1,16,0.1,or_greater"), "set_directivity_sharpness", "get_directivity_sharpness");

	ClassDB::bind_method(D_METHOD("set_depth", "depth"), &AmplitudeListener2D::set_depth);
	ClassDB::bind_method(D_METHOD("get_depth"), &AmplitudeListener2D::get_depth);
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "depth"), "set_depth", "get_depth");
}

void AmplitudeListener2D::_notification(int p_what) {
	switch (p_what) {
		case NOTIFICATION_ENTER_TREE: {
			if (Engine::get_singleton()->is_editor_hint() || _registered) {
				return;
			}
			_registered = true;
			set_process(true);
			_core.set_owner(this);
			_core.register_node();
			AmplitudeService::get().register_client(this);
		} break;
		case NOTIFICATION_EXIT_TREE: {
			if (!_registered) {
				return;
			}
			_registered = false;
			AmplitudeService::get().unregister_client(this);
			on_engine_stopping();
			_core.unregister_node();
			_core.set_owner(nullptr);
		} break;
		case NOTIFICATION_PROCESS: {
			if (_core.valid()) {
				_core.push_transform_2d(get_global_transform(), _depth, amplitude_godot::scene_units_per_meter());
			}
		} break;
	}
}

void AmplitudeListener2D::on_engine_started() {
	_core.set_directivity(_directivity, _sharpness);
	_core.create(static_cast<uint64_t>(get_instance_id()));
	if (_core.valid()) {
		_core.push_transform_2d(get_global_transform(), _depth, amplitude_godot::scene_units_per_meter());
	}
}

void AmplitudeListener2D::on_engine_stopping() {
	_core.release();
}

void AmplitudeListener2D::set_is_default(bool is_default) {
	_core.set_default(is_default);
}

bool AmplitudeListener2D::is_default() const {
	return _core.is_default();
}

void AmplitudeListener2D::set_directivity(float directivity) {
	_directivity = CLAMP(directivity, 0.0f, 1.0f);
	_core.set_directivity(_directivity, _sharpness);
}

float AmplitudeListener2D::get_directivity() const {
	return _directivity;
}

void AmplitudeListener2D::set_directivity_sharpness(float sharpness) {
	_sharpness = MAX(sharpness, 1.0f);
	_core.set_directivity(_directivity, _sharpness);
}

float AmplitudeListener2D::get_directivity_sharpness() const {
	return _sharpness;
}

void AmplitudeListener2D::set_depth(float depth) {
	_depth = depth;
}

float AmplitudeListener2D::get_depth() const {
	return _depth;
}

void AmplitudeListener3D::_bind_methods() {
	ClassDB::bind_method(D_METHOD("set_is_default", "is_default"), &AmplitudeListener3D::set_is_default);
	ClassDB::bind_method(D_METHOD("is_default"), &AmplitudeListener3D::is_default);
	ADD_PROPERTY(PropertyInfo(Variant::BOOL, "is_default"), "set_is_default", "is_default");

	ClassDB::bind_method(D_METHOD("set_directivity", "directivity"), &AmplitudeListener3D::set_directivity);
	ClassDB::bind_method(D_METHOD("get_directivity"), &AmplitudeListener3D::get_directivity);
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "directivity", PROPERTY_HINT_RANGE, "0,1,0.01"), "set_directivity", "get_directivity");

	ClassDB::bind_method(D_METHOD("set_directivity_sharpness", "sharpness"), &AmplitudeListener3D::set_directivity_sharpness);
	ClassDB::bind_method(D_METHOD("get_directivity_sharpness"), &AmplitudeListener3D::get_directivity_sharpness);
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "directivity_sharpness", PROPERTY_HINT_RANGE, "1,16,0.1,or_greater"), "set_directivity_sharpness", "get_directivity_sharpness");
}

void AmplitudeListener3D::_notification(int p_what) {
	switch (p_what) {
		case NOTIFICATION_ENTER_TREE: {
			if (Engine::get_singleton()->is_editor_hint() || _registered) {
				return;
			}
			_registered = true;
			set_process(true);
			_core.set_owner(this);
			_core.register_node();
			AmplitudeService::get().register_client(this);
		} break;
		case NOTIFICATION_EXIT_TREE: {
			if (!_registered) {
				return;
			}
			_registered = false;
			AmplitudeService::get().unregister_client(this);
			on_engine_stopping();
			_core.unregister_node();
			_core.set_owner(nullptr);
		} break;
		case NOTIFICATION_PROCESS: {
			if (_core.valid()) {
				_core.push_transform_3d(get_global_transform(), amplitude_godot::scene_units_per_meter());
			}
		} break;
	}
}

void AmplitudeListener3D::on_engine_started() {
	_core.set_directivity(_directivity, _sharpness);
	_core.create(static_cast<uint64_t>(get_instance_id()));
	if (_core.valid()) {
		_core.push_transform_3d(get_global_transform(), amplitude_godot::scene_units_per_meter());
	}
}

void AmplitudeListener3D::on_engine_stopping() {
	_core.release();
}

void AmplitudeListener3D::set_is_default(bool is_default) {
	_core.set_default(is_default);
}

bool AmplitudeListener3D::is_default() const {
	return _core.is_default();
}

void AmplitudeListener3D::set_directivity(float directivity) {
	_directivity = CLAMP(directivity, 0.0f, 1.0f);
	_core.set_directivity(_directivity, _sharpness);
}

float AmplitudeListener3D::get_directivity() const {
	return _directivity;
}

void AmplitudeListener3D::set_directivity_sharpness(float sharpness) {
	_sharpness = MAX(sharpness, 1.0f);
	_core.set_directivity(_directivity, _sharpness);
}

float AmplitudeListener3D::get_directivity_sharpness() const {
	return _sharpness;
}
