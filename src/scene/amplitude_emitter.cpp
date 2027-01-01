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

#include "scene/amplitude_emitter.h"

#ifdef TOOLS_ENABLED
#include "editor/attenuation_dictionary.h"
#endif
#include "scene/configuration_warnings.h"
#include "scene/scene_transforms.h"
#include "scene/spatial_convert.h"

#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/core/object.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

using namespace godot;
using amplitude_godot::AmplitudeService;

AMPLITUDE_OBSTRUCTION_DEFINE(AmplitudeEmitter2D)

void AmplitudeEmitter2D::apply_obstruction() {
	_core.entity().set_obstruction(static_cast<amplitude_godot::spatial::ObstructionMode>(static_cast<int>(_obstruction_mode)), _obstruction_mask);
	update_configuration_warnings();
}

void AmplitudeEmitter2D::_bind_methods() {
	AMPLITUDE_OBSTRUCTION_BIND(AmplitudeEmitter2D, PROPERTY_HINT_LAYERS_2D_PHYSICS)

	ClassDB::bind_method(D_METHOD("set_sound", "sound"), &AmplitudeEmitter2D::set_sound);
	ClassDB::bind_method(D_METHOD("get_sound"), &AmplitudeEmitter2D::get_sound);
	ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "sound", PROPERTY_HINT_RESOURCE_TYPE, "AmplitudeSoundObjectRef"), "set_sound", "get_sound");

	ClassDB::bind_method(D_METHOD("set_play_on", "play_on"), &AmplitudeEmitter2D::set_play_on);
	ClassDB::bind_method(D_METHOD("get_play_on"), &AmplitudeEmitter2D::get_play_on);
	ADD_PROPERTY(PropertyInfo(Variant::INT, "play_on", PROPERTY_HINT_ENUM, "None,Enter Tree,Ready"), "set_play_on", "get_play_on");

	ClassDB::bind_method(D_METHOD("set_stop_on", "stop_on"), &AmplitudeEmitter2D::set_stop_on);
	ClassDB::bind_method(D_METHOD("get_stop_on"), &AmplitudeEmitter2D::get_stop_on);
	ADD_PROPERTY(PropertyInfo(Variant::INT, "stop_on", PROPERTY_HINT_ENUM, "None,Exit Tree"), "set_stop_on", "get_stop_on");

	ClassDB::bind_method(D_METHOD("set_stop_fade", "fade"), &AmplitudeEmitter2D::set_stop_fade);
	ClassDB::bind_method(D_METHOD("get_stop_fade"), &AmplitudeEmitter2D::get_stop_fade);
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "stop_fade", PROPERTY_HINT_RANGE, "0,10,0.01,or_greater,suffix:s"), "set_stop_fade", "get_stop_fade");

	ClassDB::bind_method(D_METHOD("set_gain", "gain"), &AmplitudeEmitter2D::set_gain);
	ClassDB::bind_method(D_METHOD("get_gain"), &AmplitudeEmitter2D::get_gain);
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "gain", PROPERTY_HINT_RANGE, "0,2,0.01,or_greater"), "set_gain", "get_gain");

	ClassDB::bind_method(D_METHOD("set_spatialization", "spatialization"), &AmplitudeEmitter2D::set_spatialization);
	ClassDB::bind_method(D_METHOD("get_spatialization"), &AmplitudeEmitter2D::get_spatialization);
	ADD_PROPERTY(PropertyInfo(Variant::INT, "spatialization", PROPERTY_HINT_ENUM, "Auto,Entity,Position,None"), "set_spatialization", "get_spatialization");

	ClassDB::bind_method(D_METHOD("set_instance_mode", "mode"), &AmplitudeEmitter2D::set_instance_mode);
	ClassDB::bind_method(D_METHOD("get_instance_mode"), &AmplitudeEmitter2D::get_instance_mode);
	ADD_PROPERTY(PropertyInfo(Variant::INT, "instance_mode", PROPERTY_HINT_ENUM, "None,Blended,Separate"), "set_instance_mode", "get_instance_mode");

	ClassDB::bind_method(D_METHOD("set_instances", "paths"), &AmplitudeEmitter2D::set_instances);
	ClassDB::bind_method(D_METHOD("get_instances"), &AmplitudeEmitter2D::get_instances);
	ADD_PROPERTY(PropertyInfo(Variant::ARRAY, "instances", PROPERTY_HINT_TYPE_STRING, String::num_int64(Variant::NODE_PATH) + "/" + String::num_int64(PROPERTY_HINT_NODE_PATH_VALID_TYPES) + ":AmplitudeSoundInstance2D"), "set_instances", "get_instances");

	ClassDB::bind_method(D_METHOD("add_instance", "instance"), &AmplitudeEmitter2D::add_instance);
	ClassDB::bind_method(D_METHOD("remove_instance", "instance"), &AmplitudeEmitter2D::remove_instance);
	ClassDB::bind_method(D_METHOD("get_bound_instance_count"), &AmplitudeEmitter2D::get_bound_instance_count);

	ClassDB::bind_method(D_METHOD("set_attached", "attached"), &AmplitudeEmitter2D::set_attached);
	ClassDB::bind_method(D_METHOD("is_attached"), &AmplitudeEmitter2D::is_attached);
	ADD_PROPERTY(PropertyInfo(Variant::BOOL, "attached"), "set_attached", "is_attached");

	ClassDB::bind_method(D_METHOD("set_directivity", "directivity"), &AmplitudeEmitter2D::set_directivity);
	ClassDB::bind_method(D_METHOD("get_directivity"), &AmplitudeEmitter2D::get_directivity);
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "directivity", PROPERTY_HINT_RANGE, "0,1,0.01"), "set_directivity", "get_directivity");

	ClassDB::bind_method(D_METHOD("set_directivity_sharpness", "sharpness"), &AmplitudeEmitter2D::set_directivity_sharpness);
	ClassDB::bind_method(D_METHOD("get_directivity_sharpness"), &AmplitudeEmitter2D::get_directivity_sharpness);
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "directivity_sharpness", PROPERTY_HINT_RANGE, "1,16,0.1,or_greater"), "set_directivity_sharpness", "get_directivity_sharpness");

	ClassDB::bind_method(D_METHOD("set_depth", "depth"), &AmplitudeEmitter2D::set_depth);
	ClassDB::bind_method(D_METHOD("get_depth"), &AmplitudeEmitter2D::get_depth);
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "depth"), "set_depth", "get_depth");

	ClassDB::bind_method(D_METHOD("play"), &AmplitudeEmitter2D::play);
	ClassDB::bind_method(D_METHOD("stop", "fade"), &AmplitudeEmitter2D::stop, DEFVAL(-1.0));
	ClassDB::bind_method(D_METHOD("pause", "fade"), &AmplitudeEmitter2D::pause, DEFVAL(0.0));
	ClassDB::bind_method(D_METHOD("resume", "fade"), &AmplitudeEmitter2D::resume, DEFVAL(0.0));
	ClassDB::bind_method(D_METHOD("is_playing"), &AmplitudeEmitter2D::is_playing);
	ClassDB::bind_method(D_METHOD("get_channel"), &AmplitudeEmitter2D::get_channel);
	ClassDB::bind_method(D_METHOD("_get_entity_owner_for_tests"), &AmplitudeEmitter2D::get_entity_owner_for_tests);
	ClassDB::bind_method(D_METHOD("_get_spatial_state_for_tests"), &AmplitudeEmitter2D::get_spatial_state_for_tests);
#ifdef TOOLS_ENABLED
	AMPLITUDE_EDITOR_OUTLINE_2D_BIND(AmplitudeEmitter2D)
	ClassDB::bind_method(D_METHOD("_set_editor_attenuation", "shape"), &AmplitudeEmitter2D::_set_editor_attenuation);
#endif
	ClassDB::bind_method(D_METHOD("_get_configuration_warnings_for_tests"), &AmplitudeEmitter2D::_get_configuration_warnings);
	ClassDB::bind_method(D_METHOD("_on_channel_event", "code"), &AmplitudeEmitter2D::_on_channel_event);

	BIND_ENUM_CONSTANT(PLAY_ON_NONE);
	BIND_ENUM_CONSTANT(PLAY_ON_ENTER_TREE);
	BIND_ENUM_CONSTANT(PLAY_ON_READY);
	BIND_ENUM_CONSTANT(STOP_ON_NONE);
	BIND_ENUM_CONSTANT(STOP_ON_EXIT_TREE);
	BIND_ENUM_CONSTANT(SPATIALIZATION_AUTO);
	BIND_ENUM_CONSTANT(SPATIALIZATION_ENTITY);
	BIND_ENUM_CONSTANT(SPATIALIZATION_POSITION);
	BIND_ENUM_CONSTANT(SPATIALIZATION_NONE);
	BIND_ENUM_CONSTANT(INSTANCE_MODE_NONE);
	BIND_ENUM_CONSTANT(INSTANCE_MODE_BLENDED);
	BIND_ENUM_CONSTANT(INSTANCE_MODE_SEPARATE);

	ADD_SIGNAL(MethodInfo("started"));
	ADD_SIGNAL(MethodInfo("finished"));
	ADD_SIGNAL(MethodInfo("stopped"));
	ADD_SIGNAL(MethodInfo("paused"));
	ADD_SIGNAL(MethodInfo("resumed"));
	ADD_SIGNAL(MethodInfo("looped"));
}

void AmplitudeEmitter2D::_notification(int p_what) {
	switch (p_what) {
		case NOTIFICATION_ENTER_TREE: {
			if (Engine::get_singleton()->is_editor_hint()) {
				set_notify_transform(true); // the editor outline depends on the global scale
			}
			if (Engine::get_singleton()->is_editor_hint() || _registered) {
				return;
			}
			_registered = true;
			AmplitudeService::get().register_client(this);
			if (_play_on == PLAY_ON_ENTER_TREE) {
				autoplay();
			}
		} break;
		case NOTIFICATION_TRANSFORM_CHANGED: {
			AMPLITUDE_EDITOR_OUTLINE_2D_TRANSFORM_REDRAW()
		} break;
		case NOTIFICATION_READY: {
			_ready_done = true;
			if (_registered && _play_on == PLAY_ON_READY) {
				autoplay();
			}
		} break;
		case NOTIFICATION_EXIT_TREE: {
			if (!_registered) {
				return;
			}
			_registered = false;
			_play_pending = false;
			_restart_pending = false;
			AmplitudeService::get().unregister_client(this);
			_core.exit_tree(_stop_on == STOP_ON_EXIT_TREE, _stop_fade, world_position());
			update_process();
		} break;
		case NOTIFICATION_PROCESS: {
			push_private_transform();
			if (_spatialization == SPATIALIZATION_POSITION && _attached) {
				_core.follow(world_position());
			}
			if (_instance_mode != INSTANCE_MODE_NONE) {
				_core.reconcile(settings());
			}
		} break;
	}
}

EmitterSettings AmplitudeEmitter2D::settings() const {
	EmitterSettings result;
	result.sound = _sound;
	result.gain = _gain;
	result.spatialization = static_cast<EmitterSpatialization>(static_cast<int>(_spatialization));
	result.instance_mode = static_cast<EmitterInstanceMode>(static_cast<int>(_instance_mode));
	result.instance_paths = _instances;
	result.depth = _depth;
	return result;
}

Vector3 AmplitudeEmitter2D::world_position() const {
	const Transform2D xform = get_global_transform();
	return Vector3(xform.columns[2].x, _depth, xform.columns[2].y);
}

void AmplitudeEmitter2D::push_private_transform() {
	if (_core.entity().valid() && is_inside_tree()) {
		_core.entity().push_transform_2d(get_global_transform(), _depth, amplitude_godot::scene_units_per_meter());
	}
}

void AmplitudeEmitter2D::sync_private_entity() {
	_core.entity().set_directivity(_directivity, _sharpness);
	_core.ensure_private_entity(static_cast<EmitterSpatialization>(static_cast<int>(_spatialization)));
	push_private_transform();
}

void AmplitudeEmitter2D::update_process() {
	const bool follows = _spatialization == SPATIALIZATION_POSITION && _attached && _core.get_channel().is_valid();
	const bool instancing = _instance_mode != INSTANCE_MODE_NONE && _core.get_channel().is_valid();
	set_process(_registered && (_core.entity().valid() || follows || instancing));
}

void AmplitudeEmitter2D::_on_channel_event(int code) {
	const uint64_t id = get_instance_id();
	_core.on_event(code);
	// A handler may have freed this node.
	if (ObjectDB::get_instance(id) == nullptr) {
		return;
	}
	if (code == AmplitudeChannel::EVENT_STOP && _restart_pending && !AmplitudeService::get().is_shutting_down()) {
		// The instance mode changed while playing: the stop is done, the sound plays again in the new mode.
		_restart_pending = false;
		play();
	}
	if (ObjectDB::get_instance(id) != nullptr) {
		update_process();
	}
}

void AmplitudeEmitter2D::on_engine_started() {
	_engine_stopping = false;
	if (_play_pending) {
		// Fires once, after every client has started.
		post_deferred_play();
	}
}

void AmplitudeEmitter2D::post_deferred_play() {
	const uint64_t id = get_instance_id();
	AmplitudeService::get().post([id]() {
		if (auto *self = Object::cast_to<AmplitudeEmitter2D>(ObjectDB::get_instance(id))) {
			self->run_deferred_play();
		}
	});
}

void AmplitudeEmitter2D::autoplay() {
	// The sound may be in a bank that entered the tree with this node, and banks load in the background.
	if (!Engine::get_singleton()->is_editor_hint() && _sound.is_valid() && amplitude_refs::may_be_loading(*_sound.ptr())) {
		_play_pending = true;
		post_deferred_play();
		return;
	}
	play();
}

void AmplitudeEmitter2D::on_engine_stopping() {
	_engine_stopping = true;
	_restart_pending = false;
	const uint64_t id = get_instance_id();
	const bool was_playing = _core.engine_stopping();
	if (ObjectDB::get_instance(id) == nullptr) {
		return;
	}
	// It plays again on the next start when its play_on point has already passed.
	if (was_playing && is_inside_tree() && (_play_on == PLAY_ON_ENTER_TREE || (_play_on == PLAY_ON_READY && _ready_done))) {
		_play_pending = true;
	}
	update_process();
}

void AmplitudeEmitter2D::run_deferred_play() {
	if (_play_pending && is_inside_tree()) {
		_play_pending = false;
		autoplay();
	}
}

void AmplitudeEmitter2D::set_sound(const Ref<AmplitudeSoundObjectRef> &sound) {
	assign_ref_and_watch(this, _sound, sound);
#ifdef TOOLS_ENABLED
	if (Engine::get_singleton()->is_editor_hint() && _editor_selected) {
		_editor_attenuation = amplitude_godot::editor::attenuation_for_sound(_sound);
		queue_redraw();
	}
#endif
}

#ifdef TOOLS_ENABLED
void AmplitudeEmitter2D::_set_editor_attenuation(const Dictionary &p_shape) {
	_editor_attenuation = amplitude_godot::editor::attenuation_from_dictionary(p_shape);
	queue_redraw();
}

amplitude_godot::editor_outline_2d::Layers AmplitudeEmitter2D::_editor_layers() const {
	namespace ol = amplitude_godot::editor_outline_2d;
	namespace em = amplitude_godot::editor_model;
	ol::Layers layers;
	if (!_editor_attenuation.has_value()) {
		return layers;
	}
	const float upm = ol::units_per_meter();
	const amplitude_godot::spatial::Mat3 basis = basis_to_spatial_2d(0.0f);
	for (const bool outer : { false, true }) {
		if (auto zone = em::attenuation_zone(*_editor_attenuation, outer, upm)) {
			zone->basis = basis;
			ol::add_layer(layers, outer ? ol::kAttenuationOuter : ol::kAttenuationInner, em::outline_2d(*zone));
		}
	}
	return layers;
}

AMPLITUDE_EDITOR_OUTLINE_2D_IMPL(AmplitudeEmitter2D)
#endif

PackedStringArray AmplitudeEmitter2D::_get_configuration_warnings() const {
	PackedStringArray warnings = asset_ref_warnings(_sound, "sound");
	if (_obstruction_mode != OBSTRUCTION_MODE_NONE && (_spatialization == SPATIALIZATION_AUTO || _spatialization == SPATIALIZATION_ENTITY) && find_ancestor_entity_node(this) != nullptr) {
		warnings.push_back(amplitude_godot::kObstructionAncestorWarning);
	}
	if (_instance_mode != INSTANCE_MODE_NONE && (_spatialization == SPATIALIZATION_POSITION || _spatialization == SPATIALIZATION_NONE)) {
		warnings.push_back(amplitude_godot::kInstancingSpatializationWarning);
	}
	return warnings;
}

Ref<AmplitudeSoundObjectRef> AmplitudeEmitter2D::get_sound() const {
	return _sound;
}

void AmplitudeEmitter2D::set_play_on(PlayOn play_on) {
	_play_on = play_on;
}

AmplitudeEmitter2D::PlayOn AmplitudeEmitter2D::get_play_on() const {
	return _play_on;
}

void AmplitudeEmitter2D::set_stop_on(StopOn stop_on) {
	_stop_on = stop_on;
}

AmplitudeEmitter2D::StopOn AmplitudeEmitter2D::get_stop_on() const {
	return _stop_on;
}

void AmplitudeEmitter2D::set_stop_fade(double fade) {
	_stop_fade = MAX(fade, 0.0);
}

double AmplitudeEmitter2D::get_stop_fade() const {
	return _stop_fade;
}

void AmplitudeEmitter2D::set_gain(float gain) {
	_gain = MAX(gain, 0.0f);
	_core.set_gain(_gain);
}

float AmplitudeEmitter2D::get_gain() const {
	return _gain;
}

void AmplitudeEmitter2D::set_spatialization(Spatialization spatialization) {
	_spatialization = spatialization;
	update_configuration_warnings();
	update_process();
}

void AmplitudeEmitter2D::set_instance_mode(InstanceMode mode) {
	if (mode == _instance_mode) {
		return;
	}
	_instance_mode = mode;
	update_configuration_warnings();
	if (_registered && _core.is_restartable()) {
		// The mode cannot change on a live channel: stop, and play again once the stop was reported.
		_core.stop(0.0);
		_restart_pending = true;
	}
	update_process();
}

AmplitudeEmitter2D::InstanceMode AmplitudeEmitter2D::get_instance_mode() const {
	return _instance_mode;
}

void AmplitudeEmitter2D::set_instances(const Array &paths) {
	_instances = paths.duplicate();
}

Array AmplitudeEmitter2D::get_instances() const {
	return _instances;
}

void AmplitudeEmitter2D::add_instance(Node *node) {
	_core.add_instance(node);
}

void AmplitudeEmitter2D::remove_instance(Node *node) {
	_core.remove_instance(node);
}

int AmplitudeEmitter2D::get_bound_instance_count() const {
	return _core.bound_instance_count();
}

AmplitudeEmitter2D::Spatialization AmplitudeEmitter2D::get_spatialization() const {
	return _spatialization;
}

void AmplitudeEmitter2D::set_attached(bool attached) {
	_attached = attached;
	update_process();
}

bool AmplitudeEmitter2D::is_attached() const {
	return _attached;
}

void AmplitudeEmitter2D::set_directivity(float directivity) {
	_directivity = CLAMP(directivity, 0.0f, 1.0f);
	_core.entity().set_directivity(_directivity, _sharpness);
}

float AmplitudeEmitter2D::get_directivity() const {
	return _directivity;
}

void AmplitudeEmitter2D::set_directivity_sharpness(float sharpness) {
	_sharpness = MAX(sharpness, 1.0f);
	_core.entity().set_directivity(_directivity, _sharpness);
}

float AmplitudeEmitter2D::get_directivity_sharpness() const {
	return _sharpness;
}

void AmplitudeEmitter2D::set_depth(float depth) {
	_depth = depth;
}

float AmplitudeEmitter2D::get_depth() const {
	return _depth;
}

void AmplitudeEmitter2D::play() {
	if (Engine::get_singleton()->is_editor_hint()) {
		return;
	}
	if (!is_inside_tree()) {
		UtilityFunctions::push_error("[Amplitude] AmplitudeEmitter2D.play() needs the node to be in the scene tree");
		return;
	}
	if (!AmplitudeService::get().is_running() || _engine_stopping) {
		_play_pending = true;
		return;
	}
	_play_pending = false;
	_restart_pending = false;
	sync_private_entity();
	_core.play(settings(), world_position());
	update_process();
}

void AmplitudeEmitter2D::stop(double fade) {
	_play_pending = false;
	_restart_pending = false;
	_core.stop(fade < 0.0 ? _stop_fade : fade);
	update_process();
}

void AmplitudeEmitter2D::pause(double fade) {
	_core.pause(fade);
}

void AmplitudeEmitter2D::resume(double fade) {
	_core.resume(fade);
}

bool AmplitudeEmitter2D::is_playing() const {
	return _core.is_playing();
}

Ref<AmplitudeChannel> AmplitudeEmitter2D::get_channel() const {
	return _core.get_channel();
}

Node *AmplitudeEmitter2D::get_entity_owner_for_tests() const {
	return _core.entity_owner(static_cast<EmitterSpatialization>(static_cast<int>(_spatialization)));
}

Dictionary AmplitudeEmitter2D::get_spatial_state_for_tests() const {
	return _core.spatial_state();
}

AMPLITUDE_OBSTRUCTION_DEFINE(AmplitudeEmitter3D)

void AmplitudeEmitter3D::apply_obstruction() {
	_core.entity().set_obstruction(static_cast<amplitude_godot::spatial::ObstructionMode>(static_cast<int>(_obstruction_mode)), _obstruction_mask);
	update_configuration_warnings();
}

void AmplitudeEmitter3D::_bind_methods() {
	AMPLITUDE_OBSTRUCTION_BIND(AmplitudeEmitter3D, PROPERTY_HINT_LAYERS_3D_PHYSICS)

	ClassDB::bind_method(D_METHOD("set_sound", "sound"), &AmplitudeEmitter3D::set_sound);
	ClassDB::bind_method(D_METHOD("get_sound"), &AmplitudeEmitter3D::get_sound);
	ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "sound", PROPERTY_HINT_RESOURCE_TYPE, "AmplitudeSoundObjectRef"), "set_sound", "get_sound");

	ClassDB::bind_method(D_METHOD("set_play_on", "play_on"), &AmplitudeEmitter3D::set_play_on);
	ClassDB::bind_method(D_METHOD("get_play_on"), &AmplitudeEmitter3D::get_play_on);
	ADD_PROPERTY(PropertyInfo(Variant::INT, "play_on", PROPERTY_HINT_ENUM, "None,Enter Tree,Ready"), "set_play_on", "get_play_on");

	ClassDB::bind_method(D_METHOD("set_stop_on", "stop_on"), &AmplitudeEmitter3D::set_stop_on);
	ClassDB::bind_method(D_METHOD("get_stop_on"), &AmplitudeEmitter3D::get_stop_on);
	ADD_PROPERTY(PropertyInfo(Variant::INT, "stop_on", PROPERTY_HINT_ENUM, "None,Exit Tree"), "set_stop_on", "get_stop_on");

	ClassDB::bind_method(D_METHOD("set_stop_fade", "fade"), &AmplitudeEmitter3D::set_stop_fade);
	ClassDB::bind_method(D_METHOD("get_stop_fade"), &AmplitudeEmitter3D::get_stop_fade);
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "stop_fade", PROPERTY_HINT_RANGE, "0,10,0.01,or_greater,suffix:s"), "set_stop_fade", "get_stop_fade");

	ClassDB::bind_method(D_METHOD("set_gain", "gain"), &AmplitudeEmitter3D::set_gain);
	ClassDB::bind_method(D_METHOD("get_gain"), &AmplitudeEmitter3D::get_gain);
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "gain", PROPERTY_HINT_RANGE, "0,2,0.01,or_greater"), "set_gain", "get_gain");

	ClassDB::bind_method(D_METHOD("set_spatialization", "spatialization"), &AmplitudeEmitter3D::set_spatialization);
	ClassDB::bind_method(D_METHOD("get_spatialization"), &AmplitudeEmitter3D::get_spatialization);
	ADD_PROPERTY(PropertyInfo(Variant::INT, "spatialization", PROPERTY_HINT_ENUM, "Auto,Entity,Position,None"), "set_spatialization", "get_spatialization");

	ClassDB::bind_method(D_METHOD("set_instance_mode", "mode"), &AmplitudeEmitter3D::set_instance_mode);
	ClassDB::bind_method(D_METHOD("get_instance_mode"), &AmplitudeEmitter3D::get_instance_mode);
	ADD_PROPERTY(PropertyInfo(Variant::INT, "instance_mode", PROPERTY_HINT_ENUM, "None,Blended,Separate"), "set_instance_mode", "get_instance_mode");

	ClassDB::bind_method(D_METHOD("set_instances", "paths"), &AmplitudeEmitter3D::set_instances);
	ClassDB::bind_method(D_METHOD("get_instances"), &AmplitudeEmitter3D::get_instances);
	ADD_PROPERTY(PropertyInfo(Variant::ARRAY, "instances", PROPERTY_HINT_TYPE_STRING, String::num_int64(Variant::NODE_PATH) + "/" + String::num_int64(PROPERTY_HINT_NODE_PATH_VALID_TYPES) + ":AmplitudeSoundInstance3D"), "set_instances", "get_instances");

	ClassDB::bind_method(D_METHOD("add_instance", "instance"), &AmplitudeEmitter3D::add_instance);
	ClassDB::bind_method(D_METHOD("remove_instance", "instance"), &AmplitudeEmitter3D::remove_instance);
	ClassDB::bind_method(D_METHOD("get_bound_instance_count"), &AmplitudeEmitter3D::get_bound_instance_count);

	ClassDB::bind_method(D_METHOD("set_attached", "attached"), &AmplitudeEmitter3D::set_attached);
	ClassDB::bind_method(D_METHOD("is_attached"), &AmplitudeEmitter3D::is_attached);
	ADD_PROPERTY(PropertyInfo(Variant::BOOL, "attached"), "set_attached", "is_attached");

	ClassDB::bind_method(D_METHOD("set_directivity", "directivity"), &AmplitudeEmitter3D::set_directivity);
	ClassDB::bind_method(D_METHOD("get_directivity"), &AmplitudeEmitter3D::get_directivity);
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "directivity", PROPERTY_HINT_RANGE, "0,1,0.01"), "set_directivity", "get_directivity");

	ClassDB::bind_method(D_METHOD("set_directivity_sharpness", "sharpness"), &AmplitudeEmitter3D::set_directivity_sharpness);
	ClassDB::bind_method(D_METHOD("get_directivity_sharpness"), &AmplitudeEmitter3D::get_directivity_sharpness);
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "directivity_sharpness", PROPERTY_HINT_RANGE, "1,16,0.1,or_greater"), "set_directivity_sharpness", "get_directivity_sharpness");

	ClassDB::bind_method(D_METHOD("play"), &AmplitudeEmitter3D::play);
	ClassDB::bind_method(D_METHOD("stop", "fade"), &AmplitudeEmitter3D::stop, DEFVAL(-1.0));
	ClassDB::bind_method(D_METHOD("pause", "fade"), &AmplitudeEmitter3D::pause, DEFVAL(0.0));
	ClassDB::bind_method(D_METHOD("resume", "fade"), &AmplitudeEmitter3D::resume, DEFVAL(0.0));
	ClassDB::bind_method(D_METHOD("is_playing"), &AmplitudeEmitter3D::is_playing);
	ClassDB::bind_method(D_METHOD("get_channel"), &AmplitudeEmitter3D::get_channel);
	ClassDB::bind_method(D_METHOD("_get_entity_owner_for_tests"), &AmplitudeEmitter3D::get_entity_owner_for_tests);
	ClassDB::bind_method(D_METHOD("_get_spatial_state_for_tests"), &AmplitudeEmitter3D::get_spatial_state_for_tests);
	ClassDB::bind_method(D_METHOD("_get_configuration_warnings_for_tests"), &AmplitudeEmitter3D::_get_configuration_warnings);
	ClassDB::bind_method(D_METHOD("_on_channel_event", "code"), &AmplitudeEmitter3D::_on_channel_event);

	BIND_ENUM_CONSTANT(PLAY_ON_NONE);
	BIND_ENUM_CONSTANT(PLAY_ON_ENTER_TREE);
	BIND_ENUM_CONSTANT(PLAY_ON_READY);
	BIND_ENUM_CONSTANT(STOP_ON_NONE);
	BIND_ENUM_CONSTANT(STOP_ON_EXIT_TREE);
	BIND_ENUM_CONSTANT(SPATIALIZATION_AUTO);
	BIND_ENUM_CONSTANT(SPATIALIZATION_ENTITY);
	BIND_ENUM_CONSTANT(SPATIALIZATION_POSITION);
	BIND_ENUM_CONSTANT(SPATIALIZATION_NONE);
	BIND_ENUM_CONSTANT(INSTANCE_MODE_NONE);
	BIND_ENUM_CONSTANT(INSTANCE_MODE_BLENDED);
	BIND_ENUM_CONSTANT(INSTANCE_MODE_SEPARATE);

	ADD_SIGNAL(MethodInfo("started"));
	ADD_SIGNAL(MethodInfo("finished"));
	ADD_SIGNAL(MethodInfo("stopped"));
	ADD_SIGNAL(MethodInfo("paused"));
	ADD_SIGNAL(MethodInfo("resumed"));
	ADD_SIGNAL(MethodInfo("looped"));
}

void AmplitudeEmitter3D::_notification(int p_what) {
	switch (p_what) {
		case NOTIFICATION_ENTER_TREE: {
			if (Engine::get_singleton()->is_editor_hint()) {
				set_notify_transform(true); // the editor outline depends on the global scale
			}
			if (Engine::get_singleton()->is_editor_hint() || _registered) {
				return;
			}
			_registered = true;
			AmplitudeService::get().register_client(this);
			if (_play_on == PLAY_ON_ENTER_TREE) {
				autoplay();
			}
		} break;
		case NOTIFICATION_TRANSFORM_CHANGED: {
			if (Engine::get_singleton()->is_editor_hint()) {
				update_gizmos();
			}
		} break;
		case NOTIFICATION_READY: {
			_ready_done = true;
			if (_registered && _play_on == PLAY_ON_READY) {
				autoplay();
			}
		} break;
		case NOTIFICATION_EXIT_TREE: {
			if (!_registered) {
				return;
			}
			_registered = false;
			_play_pending = false;
			_restart_pending = false;
			AmplitudeService::get().unregister_client(this);
			_core.exit_tree(_stop_on == STOP_ON_EXIT_TREE, _stop_fade, world_position());
			update_process();
		} break;
		case NOTIFICATION_PROCESS: {
			push_private_transform();
			if (_spatialization == SPATIALIZATION_POSITION && _attached) {
				_core.follow(world_position());
			}
			if (_instance_mode != INSTANCE_MODE_NONE) {
				_core.reconcile(settings());
			}
		} break;
	}
}

EmitterSettings AmplitudeEmitter3D::settings() const {
	EmitterSettings result;
	result.sound = _sound;
	result.gain = _gain;
	result.spatialization = static_cast<EmitterSpatialization>(static_cast<int>(_spatialization));
	result.instance_mode = static_cast<EmitterInstanceMode>(static_cast<int>(_instance_mode));
	result.instance_paths = _instances;
	return result;
}

Vector3 AmplitudeEmitter3D::world_position() const {
	return get_global_transform().origin;
}

void AmplitudeEmitter3D::push_private_transform() {
	if (_core.entity().valid() && is_inside_tree()) {
		_core.entity().push_transform_3d(get_global_transform(), amplitude_godot::scene_units_per_meter());
	}
}

void AmplitudeEmitter3D::sync_private_entity() {
	_core.entity().set_directivity(_directivity, _sharpness);
	_core.ensure_private_entity(static_cast<EmitterSpatialization>(static_cast<int>(_spatialization)));
	push_private_transform();
}

void AmplitudeEmitter3D::update_process() {
	const bool follows = _spatialization == SPATIALIZATION_POSITION && _attached && _core.get_channel().is_valid();
	const bool instancing = _instance_mode != INSTANCE_MODE_NONE && _core.get_channel().is_valid();
	set_process(_registered && (_core.entity().valid() || follows || instancing));
}

void AmplitudeEmitter3D::_on_channel_event(int code) {
	const uint64_t id = get_instance_id();
	_core.on_event(code);
	// A handler may have freed this node.
	if (ObjectDB::get_instance(id) == nullptr) {
		return;
	}
	if (code == AmplitudeChannel::EVENT_STOP && _restart_pending && !AmplitudeService::get().is_shutting_down()) {
		// The instance mode changed while playing: the stop is done, the sound plays again in the new mode.
		_restart_pending = false;
		play();
	}
	if (ObjectDB::get_instance(id) != nullptr) {
		update_process();
	}
}

void AmplitudeEmitter3D::on_engine_started() {
	_engine_stopping = false;
	if (_play_pending) {
		// Fires once, after every client has started.
		post_deferred_play();
	}
}

void AmplitudeEmitter3D::post_deferred_play() {
	const uint64_t id = get_instance_id();
	AmplitudeService::get().post([id]() {
		if (auto *self = Object::cast_to<AmplitudeEmitter3D>(ObjectDB::get_instance(id))) {
			self->run_deferred_play();
		}
	});
}

void AmplitudeEmitter3D::autoplay() {
	// The sound may be in a bank that entered the tree with this node, and banks load in the background.
	if (!Engine::get_singleton()->is_editor_hint() && _sound.is_valid() && amplitude_refs::may_be_loading(*_sound.ptr())) {
		_play_pending = true;
		post_deferred_play();
		return;
	}
	play();
}

void AmplitudeEmitter3D::on_engine_stopping() {
	_engine_stopping = true;
	_restart_pending = false;
	const uint64_t id = get_instance_id();
	const bool was_playing = _core.engine_stopping();
	if (ObjectDB::get_instance(id) == nullptr) {
		return;
	}
	// It plays again on the next start when its play_on point has already passed.
	if (was_playing && is_inside_tree() && (_play_on == PLAY_ON_ENTER_TREE || (_play_on == PLAY_ON_READY && _ready_done))) {
		_play_pending = true;
	}
	update_process();
}

void AmplitudeEmitter3D::run_deferred_play() {
	if (_play_pending && is_inside_tree()) {
		_play_pending = false;
		autoplay();
	}
}

void AmplitudeEmitter3D::set_sound(const Ref<AmplitudeSoundObjectRef> &sound) {
	assign_ref_and_watch(this, _sound, sound);
	if (Engine::get_singleton()->is_editor_hint()) {
		update_gizmos();
	}
}

PackedStringArray AmplitudeEmitter3D::_get_configuration_warnings() const {
	PackedStringArray warnings = asset_ref_warnings(_sound, "sound");
	if (_obstruction_mode != OBSTRUCTION_MODE_NONE && (_spatialization == SPATIALIZATION_AUTO || _spatialization == SPATIALIZATION_ENTITY) && find_ancestor_entity_node(this) != nullptr) {
		warnings.push_back(amplitude_godot::kObstructionAncestorWarning);
	}
	if (_instance_mode != INSTANCE_MODE_NONE && (_spatialization == SPATIALIZATION_POSITION || _spatialization == SPATIALIZATION_NONE)) {
		warnings.push_back(amplitude_godot::kInstancingSpatializationWarning);
	}
	return warnings;
}

Ref<AmplitudeSoundObjectRef> AmplitudeEmitter3D::get_sound() const {
	return _sound;
}

void AmplitudeEmitter3D::set_play_on(PlayOn play_on) {
	_play_on = play_on;
}

AmplitudeEmitter3D::PlayOn AmplitudeEmitter3D::get_play_on() const {
	return _play_on;
}

void AmplitudeEmitter3D::set_stop_on(StopOn stop_on) {
	_stop_on = stop_on;
}

AmplitudeEmitter3D::StopOn AmplitudeEmitter3D::get_stop_on() const {
	return _stop_on;
}

void AmplitudeEmitter3D::set_stop_fade(double fade) {
	_stop_fade = MAX(fade, 0.0);
}

double AmplitudeEmitter3D::get_stop_fade() const {
	return _stop_fade;
}

void AmplitudeEmitter3D::set_gain(float gain) {
	_gain = MAX(gain, 0.0f);
	_core.set_gain(_gain);
}

float AmplitudeEmitter3D::get_gain() const {
	return _gain;
}

void AmplitudeEmitter3D::set_spatialization(Spatialization spatialization) {
	_spatialization = spatialization;
	update_configuration_warnings();
	update_process();
}

void AmplitudeEmitter3D::set_instance_mode(InstanceMode mode) {
	if (mode == _instance_mode) {
		return;
	}
	_instance_mode = mode;
	update_configuration_warnings();
	if (_registered && _core.is_restartable()) {
		// The mode cannot change on a live channel: stop, and play again once the stop was reported.
		_core.stop(0.0);
		_restart_pending = true;
	}
	update_process();
}

AmplitudeEmitter3D::InstanceMode AmplitudeEmitter3D::get_instance_mode() const {
	return _instance_mode;
}

void AmplitudeEmitter3D::set_instances(const Array &paths) {
	_instances = paths.duplicate();
}

Array AmplitudeEmitter3D::get_instances() const {
	return _instances;
}

void AmplitudeEmitter3D::add_instance(Node *node) {
	_core.add_instance(node);
}

void AmplitudeEmitter3D::remove_instance(Node *node) {
	_core.remove_instance(node);
}

int AmplitudeEmitter3D::get_bound_instance_count() const {
	return _core.bound_instance_count();
}

AmplitudeEmitter3D::Spatialization AmplitudeEmitter3D::get_spatialization() const {
	return _spatialization;
}

void AmplitudeEmitter3D::set_attached(bool attached) {
	_attached = attached;
	update_process();
}

bool AmplitudeEmitter3D::is_attached() const {
	return _attached;
}

void AmplitudeEmitter3D::set_directivity(float directivity) {
	_directivity = CLAMP(directivity, 0.0f, 1.0f);
	_core.entity().set_directivity(_directivity, _sharpness);
}

float AmplitudeEmitter3D::get_directivity() const {
	return _directivity;
}

void AmplitudeEmitter3D::set_directivity_sharpness(float sharpness) {
	_sharpness = MAX(sharpness, 1.0f);
	_core.entity().set_directivity(_directivity, _sharpness);
}

float AmplitudeEmitter3D::get_directivity_sharpness() const {
	return _sharpness;
}

void AmplitudeEmitter3D::play() {
	if (Engine::get_singleton()->is_editor_hint()) {
		return;
	}
	if (!is_inside_tree()) {
		UtilityFunctions::push_error("[Amplitude] AmplitudeEmitter3D.play() needs the node to be in the scene tree");
		return;
	}
	if (!AmplitudeService::get().is_running() || _engine_stopping) {
		_play_pending = true;
		return;
	}
	_play_pending = false;
	_restart_pending = false;
	sync_private_entity();
	_core.play(settings(), world_position());
	update_process();
}

void AmplitudeEmitter3D::stop(double fade) {
	_play_pending = false;
	_restart_pending = false;
	_core.stop(fade < 0.0 ? _stop_fade : fade);
	update_process();
}

void AmplitudeEmitter3D::pause(double fade) {
	_core.pause(fade);
}

void AmplitudeEmitter3D::resume(double fade) {
	_core.resume(fade);
}

bool AmplitudeEmitter3D::is_playing() const {
	return _core.is_playing();
}

Ref<AmplitudeChannel> AmplitudeEmitter3D::get_channel() const {
	return _core.get_channel();
}

Node *AmplitudeEmitter3D::get_entity_owner_for_tests() const {
	return _core.entity_owner(static_cast<EmitterSpatialization>(static_cast<int>(_spatialization)));
}

Dictionary AmplitudeEmitter3D::get_spatial_state_for_tests() const {
	return _core.spatial_state();
}
