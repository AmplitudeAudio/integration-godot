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
using namespace SparkyStudios::Audio::Amplitude;
using amplitude_godot::AmplitudeService;

void AmplitudeListener2D::_bind_methods() {
	ClassDB::bind_method(D_METHOD("set_is_default", "is_default"), &AmplitudeListener2D::set_is_default);
	ClassDB::bind_method(D_METHOD("is_default"), &AmplitudeListener2D::is_default);
	ADD_PROPERTY(PropertyInfo(Variant::BOOL, "is_default", PROPERTY_HINT_NONE), "set_is_default", "is_default");
}

void AmplitudeListener2D::_enter_tree() {
	if (Engine::get_singleton()->is_editor_hint() || _registered) {
		return;
	}
	_registered = true;
	AmplitudeService::get().register_client(this);
}

void AmplitudeListener2D::_exit_tree() {
	if (!_registered) {
		return;
	}
	_registered = false;
	AmplitudeService::get().unregister_client(this);
	on_engine_stopping();
}

void AmplitudeListener2D::_process(double delta) {
	if (!_listener.Valid()) {
		return;
	}
	const auto xform = get_global_transform();
	_listener.SetLocation(amplitude_godot::scene_position(xform));
	_listener.SetOrientation(amplitude_godot::scene_orientation(xform));
}

void AmplitudeListener2D::on_engine_started() {
	_listener = amEngine->AddListener(static_cast<AmListenerID>(get_instance_id()));
	_listener.SetDirectivity(_directivity, _sharpness);
	apply_default();
	_process(0.0);
}

void AmplitudeListener2D::on_engine_stopping() {
	if (_listener.Valid()) {
		clear_default();
		amEngine->RemoveListener(_listener.GetId());
		_listener.Clear();
	}
}

void AmplitudeListener2D::clear_default() {
	// Only unset the default when it is still this listener.
	const Listener current = amEngine->GetDefaultListener();
	if (_listener.Valid() && current.Valid() && current.GetId() == _listener.GetId()) {
		amEngine->SetDefaultListener(static_cast<const Listener *>(nullptr));
	}
}

void AmplitudeListener2D::apply_default() {
	if (_listener.Valid() && _is_default) {
		amEngine->SetDefaultListener(_listener.GetId());
	}
}

void AmplitudeListener2D::set_is_default(bool is_default) {
	const bool was_default = _is_default;
	_is_default = is_default;
	if (!_listener.Valid()) {
		return;
	}
	if (is_default) {
		apply_default();
	} else if (was_default) {
		clear_default();
	}
}

bool AmplitudeListener2D::is_default() const {
	return _is_default;
}

void AmplitudeListener2D::set_directivity(float directivity) {
	_directivity = directivity;
	if (_listener.Valid()) {
		_listener.SetDirectivity(_directivity, _sharpness);
	}
}

float AmplitudeListener2D::get_directivity() const {
	return _directivity;
}

void AmplitudeListener2D::set_sharpness(float sharpness) {
	_sharpness = sharpness;
	if (_listener.Valid()) {
		_listener.SetDirectivity(_directivity, _sharpness);
	}
}

float AmplitudeListener2D::get_sharpness() const {
	return _sharpness;
}

void AmplitudeListener3D::_bind_methods() {
	ClassDB::bind_method(D_METHOD("set_is_default", "is_default"), &AmplitudeListener3D::set_is_default);
	ClassDB::bind_method(D_METHOD("is_default"), &AmplitudeListener3D::is_default);
	ADD_PROPERTY(PropertyInfo(Variant::BOOL, "is_default", PROPERTY_HINT_NONE), "set_is_default", "is_default");
}

void AmplitudeListener3D::_enter_tree() {
	if (Engine::get_singleton()->is_editor_hint() || _registered) {
		return;
	}
	_registered = true;
	AmplitudeService::get().register_client(this);
}

void AmplitudeListener3D::_exit_tree() {
	if (!_registered) {
		return;
	}
	_registered = false;
	AmplitudeService::get().unregister_client(this);
	on_engine_stopping();
}

void AmplitudeListener3D::_process(double delta) {
	if (!_listener.Valid()) {
		return;
	}
	const auto xform = get_global_transform();
	_listener.SetLocation(amplitude_godot::scene_position(xform));
	_listener.SetOrientation(amplitude_godot::scene_orientation(xform));
}

void AmplitudeListener3D::on_engine_started() {
	_listener = amEngine->AddListener(static_cast<AmListenerID>(get_instance_id()));
	_listener.SetDirectivity(_directivity, _sharpness);
	apply_default();
	_process(0.0);
}

void AmplitudeListener3D::on_engine_stopping() {
	if (_listener.Valid()) {
		clear_default();
		amEngine->RemoveListener(_listener.GetId());
		_listener.Clear();
	}
}

void AmplitudeListener3D::clear_default() {
	// Only unset the default when it is still this listener.
	const Listener current = amEngine->GetDefaultListener();
	if (_listener.Valid() && current.Valid() && current.GetId() == _listener.GetId()) {
		amEngine->SetDefaultListener(static_cast<const Listener *>(nullptr));
	}
}

void AmplitudeListener3D::apply_default() {
	if (_listener.Valid() && _is_default) {
		amEngine->SetDefaultListener(_listener.GetId());
	}
}

void AmplitudeListener3D::set_is_default(bool is_default) {
	const bool was_default = _is_default;
	_is_default = is_default;
	if (!_listener.Valid()) {
		return;
	}
	if (is_default) {
		apply_default();
	} else if (was_default) {
		clear_default();
	}
}

bool AmplitudeListener3D::is_default() const {
	return _is_default;
}

void AmplitudeListener3D::set_directivity(float directivity) {
	_directivity = directivity;
	if (_listener.Valid()) {
		_listener.SetDirectivity(_directivity, _sharpness);
	}
}

float AmplitudeListener3D::get_directivity() const {
	return _directivity;
}

void AmplitudeListener3D::set_sharpness(float sharpness) {
	_sharpness = sharpness;
	if (_listener.Valid()) {
		_listener.SetDirectivity(_directivity, _sharpness);
	}
}

float AmplitudeListener3D::get_sharpness() const {
	return _sharpness;
}
