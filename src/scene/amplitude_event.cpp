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

#include "scene/configuration_warnings.h"
#include "scene/emitter_core.h"
#include "scene/scene_transforms.h"

#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/core/object.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

using namespace godot;
using amplitude_godot::AmplitudeService;

AMPLITUDE_OBSTRUCTION_DEFINE(AmplitudeEvent2D)

void AmplitudeEvent2D::apply_obstruction() {
	_core.entity().set_obstruction(static_cast<amplitude_godot::spatial::ObstructionMode>(static_cast<int>(_obstruction_mode)), _obstruction_mask);
	update_configuration_warnings();
}

void AmplitudeEvent2D::_bind_methods() {
	AMPLITUDE_OBSTRUCTION_BIND(AmplitudeEvent2D, PROPERTY_HINT_LAYERS_2D_PHYSICS)

	ClassDB::bind_method(D_METHOD("set_event", "event"), &AmplitudeEvent2D::set_event);
	ClassDB::bind_method(D_METHOD("get_event"), &AmplitudeEvent2D::get_event);
	ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "event", PROPERTY_HINT_RESOURCE_TYPE, "AmplitudeEventRef"), "set_event", "get_event");

	ClassDB::bind_method(D_METHOD("set_trigger_on", "trigger_on"), &AmplitudeEvent2D::set_trigger_on);
	ClassDB::bind_method(D_METHOD("get_trigger_on"), &AmplitudeEvent2D::get_trigger_on);
	ADD_PROPERTY(PropertyInfo(Variant::INT, "trigger_on", PROPERTY_HINT_ENUM, "None,Enter Tree,Ready"), "set_trigger_on", "get_trigger_on");

	ClassDB::bind_method(D_METHOD("set_cancel_on", "cancel_on"), &AmplitudeEvent2D::set_cancel_on);
	ClassDB::bind_method(D_METHOD("get_cancel_on"), &AmplitudeEvent2D::get_cancel_on);
	ADD_PROPERTY(PropertyInfo(Variant::INT, "cancel_on", PROPERTY_HINT_ENUM, "None,Exit Tree"), "set_cancel_on", "get_cancel_on");

	ClassDB::bind_method(D_METHOD("set_directivity", "directivity"), &AmplitudeEvent2D::set_directivity);
	ClassDB::bind_method(D_METHOD("get_directivity"), &AmplitudeEvent2D::get_directivity);
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "directivity", PROPERTY_HINT_RANGE, "0,1,0.01"), "set_directivity", "get_directivity");

	ClassDB::bind_method(D_METHOD("set_directivity_sharpness", "sharpness"), &AmplitudeEvent2D::set_directivity_sharpness);
	ClassDB::bind_method(D_METHOD("get_directivity_sharpness"), &AmplitudeEvent2D::get_directivity_sharpness);
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "directivity_sharpness", PROPERTY_HINT_RANGE, "1,16,0.1,or_greater"), "set_directivity_sharpness", "get_directivity_sharpness");

	ClassDB::bind_method(D_METHOD("set_depth", "depth"), &AmplitudeEvent2D::set_depth);
	ClassDB::bind_method(D_METHOD("get_depth"), &AmplitudeEvent2D::get_depth);
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "depth"), "set_depth", "get_depth");

	ClassDB::bind_method(D_METHOD("trigger"), &AmplitudeEvent2D::trigger);
	ClassDB::bind_method(D_METHOD("cancel_all"), &AmplitudeEvent2D::cancel_all);
	ClassDB::bind_method(D_METHOD("is_running"), &AmplitudeEvent2D::is_running);
	ClassDB::bind_method(D_METHOD("_get_entity_owner_for_tests"), &AmplitudeEvent2D::get_entity_owner_for_tests);
	ClassDB::bind_method(D_METHOD("_get_spatial_state_for_tests"), &AmplitudeEvent2D::get_spatial_state_for_tests);
	ClassDB::bind_method(D_METHOD("_get_configuration_warnings_for_tests"), &AmplitudeEvent2D::_get_configuration_warnings);
	ClassDB::bind_method(D_METHOD("_on_handle_finished", "aborted", "handle_id"), &AmplitudeEvent2D::_on_handle_finished);

	BIND_ENUM_CONSTANT(TRIGGER_ON_NONE);
	BIND_ENUM_CONSTANT(TRIGGER_ON_ENTER_TREE);
	BIND_ENUM_CONSTANT(TRIGGER_ON_READY);
	BIND_ENUM_CONSTANT(CANCEL_ON_NONE);
	BIND_ENUM_CONSTANT(CANCEL_ON_EXIT_TREE);

	ADD_SIGNAL(MethodInfo("triggered", PropertyInfo(Variant::OBJECT, "handle")));
	ADD_SIGNAL(MethodInfo("finished", PropertyInfo(Variant::OBJECT, "handle"), PropertyInfo(Variant::BOOL, "aborted")));
}

void AmplitudeEvent2D::_notification(int p_what) {
	switch (p_what) {
		case NOTIFICATION_ENTER_TREE: {
			if (Engine::get_singleton()->is_editor_hint() || _registered) {
				return;
			}
			_registered = true;
			AmplitudeService::get().register_client(this);
			if (_trigger_on == TRIGGER_ON_ENTER_TREE) {
				autotrigger();
			}
		} break;
		case NOTIFICATION_READY: {
			if (_registered && _trigger_on == TRIGGER_ON_READY) {
				autotrigger();
			}
		} break;
		case NOTIFICATION_EXIT_TREE: {
			if (!_registered) {
				return;
			}
			_registered = false;
			// Out of the tree, this node is not told when the engine stops and drops its posted task.
			_deferred_posted = false;
			AmplitudeService::get().unregister_client(this);
			_core.exit_tree(_cancel_on == CANCEL_ON_EXIT_TREE);
			update_process();
		} break;
		case NOTIFICATION_PROCESS: {
			push_private_transform();
		} break;
	}
}

void AmplitudeEvent2D::push_private_transform() {
	if (_core.entity().valid() && is_inside_tree()) {
		_core.entity().push_transform_2d(get_global_transform(), _depth, amplitude_godot::scene_units_per_meter());
	}
}

void AmplitudeEvent2D::sync_private_entity() {
	_core.entity().set_directivity(_directivity, _sharpness);
	_core.ensure_private_entity();
	push_private_transform();
}

void AmplitudeEvent2D::update_process() {
	set_process(_registered && _core.entity().valid());
}

void AmplitudeEvent2D::_on_handle_finished(bool aborted, int64_t handle_id) {
	const uint64_t id = get_instance_id();
	_core.on_handle_finished(aborted, handle_id);
	// A handler may have freed this node.
	if (ObjectDB::get_instance(id) != nullptr) {
		update_process();
	}
}

void AmplitudeEvent2D::on_engine_started() {
	_engine_stopping = false;
	if (_core.has_pending()) {
		// Fires once, after every client has started.
		post_deferred_triggers();
	}
}

void AmplitudeEvent2D::post_deferred_triggers() {
	if (_deferred_posted) {
		return;
	}
	_deferred_posted = true;
	const uint64_t id = get_instance_id();
	AmplitudeService::get().post([id]() {
		if (auto *self = Object::cast_to<AmplitudeEvent2D>(ObjectDB::get_instance(id))) {
			self->run_deferred_triggers();
		}
	});
}

void AmplitudeEvent2D::autotrigger() {
	// The event may be in a bank that entered the tree with this node, and banks load in the background.
	if (!Engine::get_singleton()->is_editor_hint() && _event.is_valid() && amplitude_refs::may_be_loading(*_event.ptr())) {
		_core.defer();
		post_deferred_triggers();
		return;
	}
	trigger();
}

void AmplitudeEvent2D::on_engine_stopping() {
	_engine_stopping = true;
	// A posted deferred-trigger task is dropped with the queue on stop: allow the next start to post again.
	_deferred_posted = false;
	const uint64_t id = get_instance_id();
	// Events do not trigger again by themselves after a restart: they are actions, not a state.
	_core.engine_stopping();
	if (ObjectDB::get_instance(id) != nullptr) {
		update_process();
	}
}

void AmplitudeEvent2D::run_deferred_triggers() {
	_deferred_posted = false;
	if (!_registered || !_core.has_pending() || !AmplitudeService::get().is_running() || _engine_stopping) {
		return;
	}
	if (_event.is_valid() && amplitude_refs::may_be_loading(*_event.ptr())) {
		post_deferred_triggers();
		return;
	}
	const uint64_t id = get_instance_id();
	sync_private_entity();
	_core.fire_pending(_event);
	if (ObjectDB::get_instance(id) != nullptr) {
		update_process();
	}
}

void AmplitudeEvent2D::set_event(const Ref<AmplitudeEventRef> &event) {
	assign_ref_and_watch(this, _event, event);
}

PackedStringArray AmplitudeEvent2D::_get_configuration_warnings() const {
	PackedStringArray warnings = asset_ref_warnings(_event, "event");
	if (_obstruction_mode != OBSTRUCTION_MODE_NONE && find_ancestor_entity_node(this) != nullptr) {
		warnings.push_back(amplitude_godot::kObstructionAncestorWarning);
	}
	return warnings;
}

Ref<AmplitudeEventRef> AmplitudeEvent2D::get_event() const {
	return _event;
}

void AmplitudeEvent2D::set_trigger_on(TriggerOn trigger_on) {
	_trigger_on = trigger_on;
}

AmplitudeEvent2D::TriggerOn AmplitudeEvent2D::get_trigger_on() const {
	return _trigger_on;
}

void AmplitudeEvent2D::set_cancel_on(CancelOn cancel_on) {
	_cancel_on = cancel_on;
}

AmplitudeEvent2D::CancelOn AmplitudeEvent2D::get_cancel_on() const {
	return _cancel_on;
}

void AmplitudeEvent2D::set_directivity(float directivity) {
	_directivity = CLAMP(directivity, 0.0f, 1.0f);
	_core.entity().set_directivity(_directivity, _sharpness);
}

float AmplitudeEvent2D::get_directivity() const {
	return _directivity;
}

void AmplitudeEvent2D::set_directivity_sharpness(float sharpness) {
	_sharpness = MAX(sharpness, 1.0f);
	_core.entity().set_directivity(_directivity, _sharpness);
}

float AmplitudeEvent2D::get_directivity_sharpness() const {
	return _sharpness;
}

void AmplitudeEvent2D::set_depth(float depth) {
	_depth = depth;
}

float AmplitudeEvent2D::get_depth() const {
	return _depth;
}

Ref<AmplitudeEventHandle> AmplitudeEvent2D::trigger() {
	if (Engine::get_singleton()->is_editor_hint()) {
		return Ref<AmplitudeEventHandle>();
	}
	if (!is_inside_tree()) {
		UtilityFunctions::push_error("[Amplitude] AmplitudeEvent2D.trigger() needs the node to be in the scene tree");
		return Ref<AmplitudeEventHandle>();
	}
	if (_event.is_null()) {
		UtilityFunctions::push_error("[Amplitude] AmplitudeEvent2D: no event is assigned");
		return Ref<AmplitudeEventHandle>();
	}
	if (!AmplitudeService::get().is_running() || _engine_stopping) {
		// Fires once all clients have started; the handle is bound then.
		return _core.defer();
	}
	const uint64_t id = get_instance_id();
	sync_private_entity();
	const Ref<AmplitudeEventHandle> handle = _core.trigger_now(_event);
	_core.release_idle_entity();
	if (handle.is_valid()) {
		emit_signal("triggered", handle);
	}
	// A handler may have freed this node.
	if (ObjectDB::get_instance(id) != nullptr) {
		update_process();
	}
	return handle;
}

void AmplitudeEvent2D::cancel_all() {
	const uint64_t id = get_instance_id();
	_core.cancel_all();
	if (ObjectDB::get_instance(id) != nullptr) {
		update_process();
	}
}

bool AmplitudeEvent2D::is_running() const {
	return _core.is_running();
}

Node *AmplitudeEvent2D::get_entity_owner_for_tests() const {
	return _core.entity_owner();
}

Dictionary AmplitudeEvent2D::get_spatial_state_for_tests() const {
	return _core.spatial_state();
}

AMPLITUDE_OBSTRUCTION_DEFINE(AmplitudeEvent3D)

void AmplitudeEvent3D::apply_obstruction() {
	_core.entity().set_obstruction(static_cast<amplitude_godot::spatial::ObstructionMode>(static_cast<int>(_obstruction_mode)), _obstruction_mask);
	update_configuration_warnings();
}

void AmplitudeEvent3D::_bind_methods() {
	AMPLITUDE_OBSTRUCTION_BIND(AmplitudeEvent3D, PROPERTY_HINT_LAYERS_3D_PHYSICS)

	ClassDB::bind_method(D_METHOD("set_event", "event"), &AmplitudeEvent3D::set_event);
	ClassDB::bind_method(D_METHOD("get_event"), &AmplitudeEvent3D::get_event);
	ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "event", PROPERTY_HINT_RESOURCE_TYPE, "AmplitudeEventRef"), "set_event", "get_event");

	ClassDB::bind_method(D_METHOD("set_trigger_on", "trigger_on"), &AmplitudeEvent3D::set_trigger_on);
	ClassDB::bind_method(D_METHOD("get_trigger_on"), &AmplitudeEvent3D::get_trigger_on);
	ADD_PROPERTY(PropertyInfo(Variant::INT, "trigger_on", PROPERTY_HINT_ENUM, "None,Enter Tree,Ready"), "set_trigger_on", "get_trigger_on");

	ClassDB::bind_method(D_METHOD("set_cancel_on", "cancel_on"), &AmplitudeEvent3D::set_cancel_on);
	ClassDB::bind_method(D_METHOD("get_cancel_on"), &AmplitudeEvent3D::get_cancel_on);
	ADD_PROPERTY(PropertyInfo(Variant::INT, "cancel_on", PROPERTY_HINT_ENUM, "None,Exit Tree"), "set_cancel_on", "get_cancel_on");

	ClassDB::bind_method(D_METHOD("set_directivity", "directivity"), &AmplitudeEvent3D::set_directivity);
	ClassDB::bind_method(D_METHOD("get_directivity"), &AmplitudeEvent3D::get_directivity);
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "directivity", PROPERTY_HINT_RANGE, "0,1,0.01"), "set_directivity", "get_directivity");

	ClassDB::bind_method(D_METHOD("set_directivity_sharpness", "sharpness"), &AmplitudeEvent3D::set_directivity_sharpness);
	ClassDB::bind_method(D_METHOD("get_directivity_sharpness"), &AmplitudeEvent3D::get_directivity_sharpness);
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "directivity_sharpness", PROPERTY_HINT_RANGE, "1,16,0.1,or_greater"), "set_directivity_sharpness", "get_directivity_sharpness");

	ClassDB::bind_method(D_METHOD("trigger"), &AmplitudeEvent3D::trigger);
	ClassDB::bind_method(D_METHOD("cancel_all"), &AmplitudeEvent3D::cancel_all);
	ClassDB::bind_method(D_METHOD("is_running"), &AmplitudeEvent3D::is_running);
	ClassDB::bind_method(D_METHOD("_get_entity_owner_for_tests"), &AmplitudeEvent3D::get_entity_owner_for_tests);
	ClassDB::bind_method(D_METHOD("_get_spatial_state_for_tests"), &AmplitudeEvent3D::get_spatial_state_for_tests);
	ClassDB::bind_method(D_METHOD("_get_configuration_warnings_for_tests"), &AmplitudeEvent3D::_get_configuration_warnings);
	ClassDB::bind_method(D_METHOD("_on_handle_finished", "aborted", "handle_id"), &AmplitudeEvent3D::_on_handle_finished);

	BIND_ENUM_CONSTANT(TRIGGER_ON_NONE);
	BIND_ENUM_CONSTANT(TRIGGER_ON_ENTER_TREE);
	BIND_ENUM_CONSTANT(TRIGGER_ON_READY);
	BIND_ENUM_CONSTANT(CANCEL_ON_NONE);
	BIND_ENUM_CONSTANT(CANCEL_ON_EXIT_TREE);

	ADD_SIGNAL(MethodInfo("triggered", PropertyInfo(Variant::OBJECT, "handle")));
	ADD_SIGNAL(MethodInfo("finished", PropertyInfo(Variant::OBJECT, "handle"), PropertyInfo(Variant::BOOL, "aborted")));
}

void AmplitudeEvent3D::_notification(int p_what) {
	switch (p_what) {
		case NOTIFICATION_ENTER_TREE: {
			if (Engine::get_singleton()->is_editor_hint() || _registered) {
				return;
			}
			_registered = true;
			AmplitudeService::get().register_client(this);
			if (_trigger_on == TRIGGER_ON_ENTER_TREE) {
				autotrigger();
			}
		} break;
		case NOTIFICATION_READY: {
			if (_registered && _trigger_on == TRIGGER_ON_READY) {
				autotrigger();
			}
		} break;
		case NOTIFICATION_EXIT_TREE: {
			if (!_registered) {
				return;
			}
			_registered = false;
			// Out of the tree, this node is not told when the engine stops and drops its posted task.
			_deferred_posted = false;
			AmplitudeService::get().unregister_client(this);
			_core.exit_tree(_cancel_on == CANCEL_ON_EXIT_TREE);
			update_process();
		} break;
		case NOTIFICATION_PROCESS: {
			push_private_transform();
		} break;
	}
}

void AmplitudeEvent3D::push_private_transform() {
	if (_core.entity().valid() && is_inside_tree()) {
		_core.entity().push_transform_3d(get_global_transform(), amplitude_godot::scene_units_per_meter());
	}
}

void AmplitudeEvent3D::sync_private_entity() {
	_core.entity().set_directivity(_directivity, _sharpness);
	_core.ensure_private_entity();
	push_private_transform();
}

void AmplitudeEvent3D::update_process() {
	set_process(_registered && _core.entity().valid());
}

void AmplitudeEvent3D::_on_handle_finished(bool aborted, int64_t handle_id) {
	const uint64_t id = get_instance_id();
	_core.on_handle_finished(aborted, handle_id);
	// A handler may have freed this node.
	if (ObjectDB::get_instance(id) != nullptr) {
		update_process();
	}
}

void AmplitudeEvent3D::on_engine_started() {
	_engine_stopping = false;
	if (_core.has_pending()) {
		// Fires once, after every client has started.
		post_deferred_triggers();
	}
}

void AmplitudeEvent3D::post_deferred_triggers() {
	if (_deferred_posted) {
		return;
	}
	_deferred_posted = true;
	const uint64_t id = get_instance_id();
	AmplitudeService::get().post([id]() {
		if (auto *self = Object::cast_to<AmplitudeEvent3D>(ObjectDB::get_instance(id))) {
			self->run_deferred_triggers();
		}
	});
}

void AmplitudeEvent3D::autotrigger() {
	// The event may be in a bank that entered the tree with this node, and banks load in the background.
	if (!Engine::get_singleton()->is_editor_hint() && _event.is_valid() && amplitude_refs::may_be_loading(*_event.ptr())) {
		_core.defer();
		post_deferred_triggers();
		return;
	}
	trigger();
}

void AmplitudeEvent3D::on_engine_stopping() {
	_engine_stopping = true;
	// A posted deferred-trigger task is dropped with the queue on stop: allow the next start to post again.
	_deferred_posted = false;
	const uint64_t id = get_instance_id();
	// Events do not trigger again by themselves after a restart: they are actions, not a state.
	_core.engine_stopping();
	if (ObjectDB::get_instance(id) != nullptr) {
		update_process();
	}
}

void AmplitudeEvent3D::run_deferred_triggers() {
	_deferred_posted = false;
	if (!_registered || !_core.has_pending() || !AmplitudeService::get().is_running() || _engine_stopping) {
		return;
	}
	if (_event.is_valid() && amplitude_refs::may_be_loading(*_event.ptr())) {
		post_deferred_triggers();
		return;
	}
	const uint64_t id = get_instance_id();
	sync_private_entity();
	_core.fire_pending(_event);
	if (ObjectDB::get_instance(id) != nullptr) {
		update_process();
	}
}

void AmplitudeEvent3D::set_event(const Ref<AmplitudeEventRef> &event) {
	assign_ref_and_watch(this, _event, event);
}

PackedStringArray AmplitudeEvent3D::_get_configuration_warnings() const {
	PackedStringArray warnings = asset_ref_warnings(_event, "event");
	if (_obstruction_mode != OBSTRUCTION_MODE_NONE && find_ancestor_entity_node(this) != nullptr) {
		warnings.push_back(amplitude_godot::kObstructionAncestorWarning);
	}
	return warnings;
}

Ref<AmplitudeEventRef> AmplitudeEvent3D::get_event() const {
	return _event;
}

void AmplitudeEvent3D::set_trigger_on(TriggerOn trigger_on) {
	_trigger_on = trigger_on;
}

AmplitudeEvent3D::TriggerOn AmplitudeEvent3D::get_trigger_on() const {
	return _trigger_on;
}

void AmplitudeEvent3D::set_cancel_on(CancelOn cancel_on) {
	_cancel_on = cancel_on;
}

AmplitudeEvent3D::CancelOn AmplitudeEvent3D::get_cancel_on() const {
	return _cancel_on;
}

void AmplitudeEvent3D::set_directivity(float directivity) {
	_directivity = CLAMP(directivity, 0.0f, 1.0f);
	_core.entity().set_directivity(_directivity, _sharpness);
}

float AmplitudeEvent3D::get_directivity() const {
	return _directivity;
}

void AmplitudeEvent3D::set_directivity_sharpness(float sharpness) {
	_sharpness = MAX(sharpness, 1.0f);
	_core.entity().set_directivity(_directivity, _sharpness);
}

float AmplitudeEvent3D::get_directivity_sharpness() const {
	return _sharpness;
}

Ref<AmplitudeEventHandle> AmplitudeEvent3D::trigger() {
	if (Engine::get_singleton()->is_editor_hint()) {
		return Ref<AmplitudeEventHandle>();
	}
	if (!is_inside_tree()) {
		UtilityFunctions::push_error("[Amplitude] AmplitudeEvent3D.trigger() needs the node to be in the scene tree");
		return Ref<AmplitudeEventHandle>();
	}
	if (_event.is_null()) {
		UtilityFunctions::push_error("[Amplitude] AmplitudeEvent3D: no event is assigned");
		return Ref<AmplitudeEventHandle>();
	}
	if (!AmplitudeService::get().is_running() || _engine_stopping) {
		// Fires once all clients have started; the handle is bound then.
		return _core.defer();
	}
	const uint64_t id = get_instance_id();
	sync_private_entity();
	const Ref<AmplitudeEventHandle> handle = _core.trigger_now(_event);
	_core.release_idle_entity();
	if (handle.is_valid()) {
		emit_signal("triggered", handle);
	}
	// A handler may have freed this node.
	if (ObjectDB::get_instance(id) != nullptr) {
		update_process();
	}
	return handle;
}

void AmplitudeEvent3D::cancel_all() {
	const uint64_t id = get_instance_id();
	_core.cancel_all();
	if (ObjectDB::get_instance(id) != nullptr) {
		update_process();
	}
}

bool AmplitudeEvent3D::is_running() const {
	return _core.is_running();
}

Node *AmplitudeEvent3D::get_entity_owner_for_tests() const {
	return _core.entity_owner();
}

Dictionary AmplitudeEvent3D::get_spatial_state_for_tests() const {
	return _core.spatial_state();
}
