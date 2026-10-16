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

#include "scene/amplitude_event.h"

#include "scene/scene_transforms.h"

#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

using namespace godot;
using namespace SparkyStudios::Audio::Amplitude;
using amplitude_godot::AmplitudeService;

// godot::Engine would otherwise shadow the SDK engine type.
using AmEngine = SparkyStudios::Audio::Amplitude::Engine;

void AmplitudeEvent2D::_bind_methods() {
	ClassDB::bind_method(D_METHOD("set_has_position", "has_position"), &AmplitudeEvent2D::set_has_position);
	ClassDB::bind_method(D_METHOD("has_position"), &AmplitudeEvent2D::has_position);
	ADD_PROPERTY(PropertyInfo(Variant::BOOL, "has_position", PROPERTY_HINT_NONE), "set_has_position", "has_position");

	ClassDB::bind_method(D_METHOD("trigger"), &AmplitudeEvent2D::trigger);
	ClassDB::bind_method(D_METHOD("cancel"), &AmplitudeEvent2D::cancel);
	ClassDB::bind_method(D_METHOD("is_triggered"), &AmplitudeEvent2D::is_triggered);

	ClassDB::bind_method(D_METHOD("set_event", "event"), &AmplitudeEvent2D::set_event);
	ClassDB::bind_method(D_METHOD("get_event"), &AmplitudeEvent2D::get_event);
	ADD_PROPERTY(PropertyInfo(Variant::STRING, "event", PROPERTY_HINT_NONE), "set_event", "get_event");

	ClassDB::bind_method(D_METHOD("set_trigger_on_ready", "trigger_on_ready"), &AmplitudeEvent2D::set_trigger_on_ready);
	ClassDB::bind_method(D_METHOD("is_trigger_on_ready"), &AmplitudeEvent2D::is_trigger_on_ready);
	ADD_PROPERTY(PropertyInfo(Variant::BOOL, "trigger_on_ready", PROPERTY_HINT_NONE), "set_trigger_on_ready", "is_trigger_on_ready");

	ADD_SIGNAL(MethodInfo("event_triggered", PropertyInfo(Variant::STRING, "event", PROPERTY_HINT_NONE)));
}

void AmplitudeEvent2D::_ready() {
	if (_trigger_on_ready) {
		trigger();
	}
}

void AmplitudeEvent2D::_enter_tree() {
	if (Engine::get_singleton()->is_editor_hint() || _registered) {
		return;
	}
	_registered = true;
	AmplitudeService::get().register_client(this);
}

void AmplitudeEvent2D::_exit_tree() {
	_trigger_pending = false;
	cancel();
	if (!_registered) {
		return;
	}
	_registered = false;
	AmplitudeService::get().unregister_client(this);
	on_engine_stopping();
}

void AmplitudeEvent2D::_process(double delta) {
	if (!_has_position || !_core.valid()) {
		return;
	}
	_core.push_transform_2d(get_global_transform(), 0.0f, amplitude_godot::scene_units_per_meter());
}

void AmplitudeEvent2D::set_has_position(bool has_position) {
	_has_position = has_position;
}

bool AmplitudeEvent2D::has_position() const {
	return _has_position;
}

void AmplitudeEvent2D::on_engine_started() {
	_core.create(static_cast<uint64_t>(get_instance_id()));
	_process(0.0);
	if (_trigger_pending) {
		_trigger_pending = false;
		trigger();
	}
}

void AmplitudeEvent2D::on_engine_stopping() {
	// Event instances must not outlive the engine.
	_canceler = EventCanceler();
	_core.release();
}

void AmplitudeEvent2D::trigger() {
	if (_event_name.is_empty() || Engine::get_singleton()->is_editor_hint()) {
		return;
	}
	if (!_core.sdk().Valid()) {
		_trigger_pending = true;
		return;
	}
	_canceler = amEngine->Trigger(AmString(_event_name.utf8().get_data()), _core.sdk());
	emit_signal("event_triggered", _event_name);
}

void AmplitudeEvent2D::cancel() {
	_trigger_pending = false;
	if (_canceler.Valid()) {
		_canceler.Cancel();
	}
}

bool AmplitudeEvent2D::is_triggered() const {
	return _canceler.Valid();
}

void AmplitudeEvent2D::set_event(const String &name) {
	_event_name = name;
}

String AmplitudeEvent2D::get_event() const {
	return _event_name;
}

void AmplitudeEvent2D::set_trigger_on_ready(bool trigger_on_ready) {
	_trigger_on_ready = trigger_on_ready;

	if (is_inside_tree() && trigger_on_ready) {
		trigger();
	}
}

bool AmplitudeEvent2D::is_trigger_on_ready() const {
	return _trigger_on_ready;
}

void AmplitudeEvent3D::_bind_methods() {
	ClassDB::bind_method(D_METHOD("set_has_position", "has_position"), &AmplitudeEvent3D::set_has_position);
	ClassDB::bind_method(D_METHOD("has_position"), &AmplitudeEvent3D::has_position);
	ADD_PROPERTY(PropertyInfo(Variant::BOOL, "has_position", PROPERTY_HINT_NONE), "set_has_position", "has_position");

	ClassDB::bind_method(D_METHOD("trigger"), &AmplitudeEvent3D::trigger);
	ClassDB::bind_method(D_METHOD("cancel"), &AmplitudeEvent3D::cancel);
	ClassDB::bind_method(D_METHOD("is_triggered"), &AmplitudeEvent3D::is_triggered);

	ClassDB::bind_method(D_METHOD("set_event", "event"), &AmplitudeEvent3D::set_event);
	ClassDB::bind_method(D_METHOD("get_event"), &AmplitudeEvent3D::get_event);
	ADD_PROPERTY(PropertyInfo(Variant::STRING, "event", PROPERTY_HINT_NONE), "set_event", "get_event");

	ClassDB::bind_method(D_METHOD("set_trigger_on_ready", "trigger_on_ready"), &AmplitudeEvent3D::set_trigger_on_ready);
	ClassDB::bind_method(D_METHOD("is_trigger_on_ready"), &AmplitudeEvent3D::is_trigger_on_ready);
	ADD_PROPERTY(PropertyInfo(Variant::BOOL, "trigger_on_ready", PROPERTY_HINT_NONE), "set_trigger_on_ready", "is_trigger_on_ready");

	ADD_SIGNAL(MethodInfo("event_triggered", PropertyInfo(Variant::STRING, "event", PROPERTY_HINT_NONE)));
}

void AmplitudeEvent3D::_ready() {
	if (_trigger_on_ready) {
		trigger();
	}
}

void AmplitudeEvent3D::_enter_tree() {
	if (Engine::get_singleton()->is_editor_hint() || _registered) {
		return;
	}
	_registered = true;
	AmplitudeService::get().register_client(this);
}

void AmplitudeEvent3D::_exit_tree() {
	_trigger_pending = false;
	cancel();
	if (!_registered) {
		return;
	}
	_registered = false;
	AmplitudeService::get().unregister_client(this);
	on_engine_stopping();
}

void AmplitudeEvent3D::_process(double delta) {
	if (!_has_position || !_core.valid()) {
		return;
	}
	_core.push_transform_3d(get_global_transform(), amplitude_godot::scene_units_per_meter());
}

void AmplitudeEvent3D::set_has_position(bool has_position) {
	_has_position = has_position;
}

bool AmplitudeEvent3D::has_position() const {
	return _has_position;
}

void AmplitudeEvent3D::on_engine_started() {
	_core.create(static_cast<uint64_t>(get_instance_id()));
	_process(0.0);
	if (_trigger_pending) {
		_trigger_pending = false;
		trigger();
	}
}

void AmplitudeEvent3D::on_engine_stopping() {
	// Event instances must not outlive the engine.
	_canceler = EventCanceler();
	_core.release();
}

void AmplitudeEvent3D::trigger() {
	if (_event_name.is_empty() || Engine::get_singleton()->is_editor_hint()) {
		return;
	}
	if (!_core.sdk().Valid()) {
		_trigger_pending = true;
		return;
	}
	_canceler = amEngine->Trigger(AmString(_event_name.utf8().get_data()), _core.sdk());
	emit_signal("event_triggered", _event_name);
}

void AmplitudeEvent3D::cancel() {
	_trigger_pending = false;
	if (_canceler.Valid()) {
		_canceler.Cancel();
	}
}

bool AmplitudeEvent3D::is_triggered() const {
	return _canceler.Valid();
}

void AmplitudeEvent3D::set_event(const String &name) {
	_event_name = name;
}

String AmplitudeEvent3D::get_event() const {
	return _event_name;
}

void AmplitudeEvent3D::set_trigger_on_ready(bool trigger_on_ready) {
	_trigger_on_ready = trigger_on_ready;

	if (is_inside_tree() && trigger_on_ready) {
		trigger();
	}
}

bool AmplitudeEvent3D::is_trigger_on_ready() const {
	return _trigger_on_ready;
}
