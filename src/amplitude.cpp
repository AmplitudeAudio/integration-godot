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

#include "amplitude.h"

#include "core/amplitude_settings.h"
#include "io/string_utils.h"
#include "runtime/amplitude_runtime.h"
#include "runtime/coordinates_godot.h"
#include "runtime/node_entity_registry.h"
#include "runtime/sdk_time.h"
#include "scene/listener_core.h"
#include "types/amplitude_channel.h"
#include "types/amplitude_event_handle.h"
#include "types/amplitude_refs.h"

#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/core/object.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

#include <SparkyStudios/Audio/Amplitude/Amplitude.h>

using amplitude_godot::AmplitudeService;

namespace godot {

Amplitude *Amplitude::singleton = nullptr;

namespace {
std::string to_std(const String &p_string) {
	const CharString utf8 = p_string.utf8();
	return std::string(utf8.get_data(), static_cast<size_t>(utf8.length()));
}
} // namespace

Amplitude *Amplitude::get_singleton() {
	return singleton;
}

Amplitude::Amplitude() {
	singleton = this;
	AmplitudeService &service = AmplitudeService::get();
	service.register_client(this);
	service.set_bank_listeners(
			[this](const std::string &file) { emit_signal("bank_loaded", String::utf8(file.c_str())); },
			[this](const std::string &file) { emit_signal("bank_unloaded", String::utf8(file.c_str())); });
}

Amplitude::~Amplitude() {
	AmplitudeService &service = AmplitudeService::get();
	service.set_bank_listeners({}, {});
	service.unregister_client(this);
	if (singleton == this) {
		singleton = nullptr;
	}
}

void Amplitude::_bind_methods() {
	ClassDB::bind_method(D_METHOD("is_running"), &Amplitude::is_running);
	ClassDB::bind_method(D_METHOD("start"), &Amplitude::start);
	ClassDB::bind_method(D_METHOD("stop"), &Amplitude::stop);

	ClassDB::bind_method(D_METHOD("load_bank", "file"), &Amplitude::load_bank);
	ClassDB::bind_method(D_METHOD("_warn_if_no_runtime"), &Amplitude::_warn_if_no_runtime);
	ClassDB::bind_method(D_METHOD("unload_bank", "file"), &Amplitude::unload_bank);
	ClassDB::bind_method(D_METHOD("is_bank_loaded", "file"), &Amplitude::is_bank_loaded);

	ClassDB::bind_method(D_METHOD("set_master_gain", "gain"), &Amplitude::set_master_gain);
	ClassDB::bind_method(D_METHOD("get_master_gain"), &Amplitude::get_master_gain);
	ClassDB::bind_method(D_METHOD("set_mute", "mute"), &Amplitude::set_mute);
	ClassDB::bind_method(D_METHOD("is_muted"), &Amplitude::is_muted);
	ClassDB::bind_method(D_METHOD("pause", "pause"), &Amplitude::pause);
	ClassDB::bind_method(D_METHOD("is_paused"), &Amplitude::is_paused);
	ClassDB::bind_method(D_METHOD("stop_all"), &Amplitude::stop_all);

	ClassDB::bind_method(D_METHOD("has_listener"), &Amplitude::has_listener);

	ClassDB::bind_method(D_METHOD("get_file_system_kind"), &Amplitude::get_file_system_kind);

	ClassDB::bind_method(D_METHOD("play", "sound", "position", "gain"), &Amplitude::play, DEFVAL(Variant()), DEFVAL(1.0f));
	ClassDB::bind_method(D_METHOD("play_on", "sound", "node", "gain"), &Amplitude::play_on, DEFVAL(1.0f));
	ClassDB::bind_method(D_METHOD("trigger_event", "event", "node"), &Amplitude::trigger_event, DEFVAL(Variant()));
	ClassDB::bind_method(D_METHOD("cancel_events", "node"), &Amplitude::cancel_events);
	ClassDB::bind_method(D_METHOD("cancel_all_events"), &Amplitude::cancel_all_events);

	ClassDB::bind_method(D_METHOD("set_rtpc", "rtpc", "value"), &Amplitude::set_rtpc);
	ClassDB::bind_method(D_METHOD("get_rtpc", "rtpc"), &Amplitude::get_rtpc);
	ClassDB::bind_method(D_METHOD("reset_rtpc", "rtpc"), &Amplitude::reset_rtpc);
	ClassDB::bind_method(D_METHOD("set_switch_state", "switch", "state"), &Amplitude::set_switch_state);
	ClassDB::bind_method(D_METHOD("get_switch_state", "switch"), &Amplitude::get_switch_state);
	ClassDB::bind_method(D_METHOD("set_bus_gain", "bus", "gain"), &Amplitude::set_bus_gain);
	ClassDB::bind_method(D_METHOD("get_bus_gain", "bus"), &Amplitude::get_bus_gain);
	ClassDB::bind_method(D_METHOD("fade_bus", "bus", "gain", "seconds"), &Amplitude::fade_bus);
	ClassDB::bind_method(D_METHOD("set_bus_mute", "bus", "mute"), &Amplitude::set_bus_mute);

	ClassDB::bind_method(D_METHOD("_on_node_channel_stopped", "entity_id"), &Amplitude::_on_node_channel_stopped);
	ClassDB::bind_method(D_METHOD("_on_node_event_finished", "aborted", "entity_id"), &Amplitude::_on_node_event_finished);
	ClassDB::bind_method(D_METHOD("_on_event_node_exiting", "node_id"), &Amplitude::_on_event_node_exiting);

	ADD_SIGNAL(MethodInfo("engine_started"));
	ADD_SIGNAL(MethodInfo("engine_stopping"));
	ADD_SIGNAL(MethodInfo("bank_loaded", PropertyInfo(Variant::STRING, "file")));
	ADD_SIGNAL(MethodInfo("bank_unloaded", PropertyInfo(Variant::STRING, "file")));
}

bool Amplitude::require_running(const char *p_method) const {
	if (AmplitudeService::get().is_running()) {
		return true;
	}
	if (_warned.insert(p_method).second) {
		UtilityFunctions::push_warning(String("[Amplitude] ") + p_method + "() called while the engine is not running");
	}
	return false;
}

bool Amplitude::is_running() const {
	return AmplitudeService::get().is_running();
}

Error Amplitude::start() {
	// The engine never runs in the editor process.
	if (Engine::get_singleton()->is_editor_hint()) {
		return ERR_UNAVAILABLE;
	}
	// Checked a frame later: the AmplitudeRuntime autoload may not be ready yet at this point.
	call_deferred("_warn_if_no_runtime");
	return AmplitudeService::get().startup(AmplitudeSettings::read());
}

void Amplitude::_warn_if_no_runtime() {
	if (!_warned_no_runtime && AmplitudeService::get().is_running() && !AmplitudeRuntimeNode::is_active()) {
		_warned_no_runtime = true;
		UtilityFunctions::push_warning("[Amplitude] no AmplitudeRuntime node is in the SceneTree: the engine will not be ticked. Enable the plugin (it adds the AmplitudeRuntime autoload) or add an AmplitudeRuntimeNode.");
	}
}

void Amplitude::stop() {
	AmplitudeService::get().shutdown();
}

Error Amplitude::load_bank(const Variant &p_bank) {
	if (!require_running("load_bank")) {
		return ERR_UNCONFIGURED;
	}
	const Ref<AmplitudeSoundBankRef> bank = AmplitudeSoundBankRef::from_variant(p_bank);
	if (bank.is_null()) {
		return ERR_INVALID_PARAMETER;
	}
	const String file = amplitude_refs::resolve_bank_file(bank);
	if (file.is_empty()) {
		return ERR_INVALID_PARAMETER;
	}
	return AmplitudeService::get().load_bank(to_std(file));
}

void Amplitude::unload_bank(const Variant &p_bank) {
	if (!require_running("unload_bank")) {
		return;
	}
	const Ref<AmplitudeSoundBankRef> bank = AmplitudeSoundBankRef::from_variant(p_bank);
	if (bank.is_null()) {
		return;
	}
	const String file = amplitude_refs::resolve_bank_file(bank);
	if (!file.is_empty()) {
		AmplitudeService::get().unload_bank(to_std(file));
	}
}

bool Amplitude::is_bank_loaded(const Variant &p_bank) const {
	if (!AmplitudeService::get().is_running()) {
		return false;
	}
	const Ref<AmplitudeSoundBankRef> bank = AmplitudeSoundBankRef::from_variant(p_bank);
	if (bank.is_null()) {
		return false;
	}
	const String file = amplitude_refs::resolve_bank_file(bank);
	return !file.is_empty() && AmplitudeService::get().banks().is_loaded(to_std(file));
}

void Amplitude::set_master_gain(float p_gain) {
	if (require_running("set_master_gain")) {
		amEngine->SetMasterGain(p_gain);
	}
}

float Amplitude::get_master_gain() const {
	return require_running("get_master_gain") ? amEngine->GetMasterGain() : 0.0f;
}

void Amplitude::set_mute(bool p_mute) {
	if (require_running("set_mute")) {
		amEngine->SetMute(p_mute);
	}
}

bool Amplitude::is_muted() const {
	return require_running("is_muted") && amEngine->IsMuted();
}

void Amplitude::pause(bool p_pause) {
	if (require_running("pause")) {
		amEngine->Pause(p_pause);
	}
}

bool Amplitude::is_paused() const {
	return require_running("is_paused") && amEngine->IsPaused();
}

void Amplitude::stop_all() {
	if (require_running("stop_all")) {
		amEngine->StopAll();
	}
}

bool Amplitude::has_listener() const {
	return ListenerCore::any_registered();
}

namespace {

namespace am = SparkyStudios::Audio::Amplitude;

/// A Play() position: absent (global entity), or a Godot-space point. Anything else is one error.
struct PlayPosition {
	bool spatial = false;
	Vector3 point;
};

bool parse_position(const Variant &p_value, PlayPosition &r_position) {
	switch (p_value.get_type()) {
		case Variant::NIL:
			return true;
		case Variant::VECTOR2: {
			// 2D maps Vector2(x, y) to Vector3(x, depth, y); depth is 0 here.
			const Vector2 v = p_value;
			r_position = { true, Vector3(v.x, 0.0f, v.y) };
			return true;
		}
		case Variant::VECTOR3:
			r_position = { true, static_cast<Vector3>(p_value) };
			return true;
		default:
			UtilityFunctions::push_error(String("[Amplitude] play() position must be null, a Vector2 or a Vector3, got: ") + Variant::get_type_name(p_value.get_type()));
			return false;
	}
}

/// Resolves the SwitchState of a switch from an int (state id) or a String/StringName (state name).
/// One error for an unsupported type or an unknown state.
const am::SwitchState *find_switch_state(am::SwitchHandle p_switch, const Variant &p_state) {
	const Variant::Type type = p_state.get_type();
	if (type != Variant::INT && type != Variant::STRING && type != Variant::STRING_NAME) {
		UtilityFunctions::push_error(String("[Amplitude] a switch state must be a state id (int) or a state name (String), got: ") + Variant::get_type_name(type));
		return nullptr;
	}
	const bool by_id = type == Variant::INT;
	const int64_t id = by_id ? static_cast<int64_t>(p_state) : 0;
	const std::string name = by_id ? std::string() : to_std(String(p_state));
	for (const am::SwitchState &state : p_switch->GetSwitchStates()) {
		if (by_id ? (id >= 0 && state.m_id == static_cast<am::AmObjectID>(id)) : state.m_name == name) {
			return &state;
		}
	}
	UtilityFunctions::push_error(String("[Amplitude] unknown switch state: ") + String(p_state));
	return nullptr;
}

} // namespace

Ref<AmplitudeChannel> Amplitude::play(const Variant &p_sound, const Variant &p_position, float p_gain) {
	if (!require_running("play")) {
		return Ref<AmplitudeChannel>();
	}
	const Ref<AmplitudeSoundObjectRef> sound = AmplitudeSoundObjectRef::from_variant(p_sound);
	PlayPosition position;
	if (sound.is_null() || !parse_position(p_position, position)) {
		return Ref<AmplitudeChannel>();
	}
	const am::AmObjectID id = static_cast<am::AmObjectID>(amplitude_refs::resolve_sound_object(*sound.ptr()));
	if (id == 0) {
		return Ref<AmplitudeChannel>();
	}
	ListenerCore::warn_if_none();
	AmplitudeService &service = AmplitudeService::get();
	const am::Channel channel = position.spatial
			? amEngine->Play(id, amplitude_godot::to_am_position(position.point, service.config().units_per_meter), p_gain)
			: amEngine->Play(id, service.global_entity(), p_gain);
	Ref<AmplitudeChannel> handle = AmplitudeChannel::wrap(channel);
	if (handle.is_null()) {
		UtilityFunctions::push_warning("[Amplitude] play(): the engine did not start the sound (no free voice?)");
	}
	return handle;
}

Ref<AmplitudeChannel> Amplitude::play_on(const Variant &p_sound, Node *p_node, float p_gain) {
	if (!require_running("play_on")) {
		return Ref<AmplitudeChannel>();
	}
	const Ref<AmplitudeSoundObjectRef> sound = AmplitudeSoundObjectRef::from_variant(p_sound);
	if (sound.is_null()) {
		return Ref<AmplitudeChannel>();
	}
	if (p_node == nullptr || !p_node->is_inside_tree()) {
		UtilityFunctions::push_error("[Amplitude] play_on() needs a node that is inside the scene tree");
		return Ref<AmplitudeChannel>();
	}
	const am::AmObjectID id = static_cast<am::AmObjectID>(amplitude_refs::resolve_sound_object(*sound.ptr()));
	if (id == 0) {
		return Ref<AmplitudeChannel>();
	}
	ListenerCore::warn_if_none();
	NodeEntityRegistry &registry = AmplitudeService::get().node_entities();
	NodeEntityRegistry::Lease lease;
	// Resolved now, never cached: the node's entity can change or disappear between calls.
	const am::Entity &entity = registry.acquire(p_node, &lease);
	Ref<AmplitudeChannel> handle = AmplitudeChannel::wrap(amEngine->Play(id, entity, p_gain));
	if (handle.is_null()) {
		UtilityFunctions::push_warning("[Amplitude] play_on(): the engine did not start the sound (no free voice?)");
		registry.release(lease.id);
	} else if (lease.id != 0) {
		// The hidden entity lives until the channel delivers Stop.
		handle->connect("stopped", Callable(this, "_on_node_channel_stopped").bind(static_cast<int64_t>(lease.id)));
	}
	return handle;
}

Ref<AmplitudeEventHandle> Amplitude::trigger_event(const Variant &p_event, Node *p_node) {
	if (!require_running("trigger_event")) {
		return Ref<AmplitudeEventHandle>();
	}
	const Ref<AmplitudeEventRef> event = AmplitudeEventRef::from_variant(p_event);
	if (event.is_null()) {
		return Ref<AmplitudeEventHandle>();
	}
	if (p_node != nullptr && !p_node->is_inside_tree()) {
		UtilityFunctions::push_error("[Amplitude] trigger_event() needs a node that is inside the scene tree");
		return Ref<AmplitudeEventHandle>();
	}
	const am::EventHandle event_handle = amplitude_refs::resolve_event(*event.ptr());
	if (event_handle == nullptr) {
		return Ref<AmplitudeEventHandle>();
	}
	ListenerCore::warn_if_none();
	AmplitudeService &service = AmplitudeService::get();
	NodeEntityRegistry::Lease lease;
	const am::Entity &entity = p_node != nullptr ? service.node_entities().acquire(p_node, &lease) : service.global_entity();
	Ref<AmplitudeEventHandle> handle = AmplitudeEventHandle::wrap(amEngine->Trigger(event_handle, entity));
	if (handle.is_null()) {
		UtilityFunctions::push_warning("[Amplitude] trigger_event(): the engine did not trigger the event");
		service.node_entities().release(lease.id);
		return handle;
	}
	if (lease.id != 0) {
		handle->connect("finished", Callable(this, "_on_node_event_finished").bind(static_cast<int64_t>(lease.id)));
	} else if (lease.owned_by_node) {
		// An SDK event instance cannot outlive the entity it runs on: when the node that holds the entity leaves the
		// tree, the events started on it are cancelled first.
		const Callable on_exit = Callable(this, "_on_event_node_exiting").bind(static_cast<int64_t>(p_node->get_instance_id()));
		if (!p_node->is_connected("tree_exiting", on_exit)) {
			p_node->connect("tree_exiting", on_exit, Object::CONNECT_ONE_SHOT);
		}
	}
	return handle;
}

void Amplitude::cancel_events(Node *p_node) {
	if (!require_running("cancel_events")) {
		return;
	}
	if (p_node == nullptr) {
		UtilityFunctions::push_error("[Amplitude] cancel_events() needs a node");
		return;
	}
	// Cancels every event running on the node's entity, including events started by an Amplitude event node.
	if (const am::Entity *entity = AmplitudeService::get().node_entities().find(p_node)) {
		amEngine->CancelEvents(*entity);
	}
}

void Amplitude::cancel_all_events() {
	if (require_running("cancel_all_events")) {
		amEngine->CancelAllEvents();
	}
}

void Amplitude::set_rtpc(const Variant &p_rtpc, float p_value) {
	if (!require_running("set_rtpc")) {
		return;
	}
	const Ref<AmplitudeRtpcRef> ref = AmplitudeRtpcRef::from_variant(p_rtpc);
	if (ref.is_null()) {
		return;
	}
	if (const am::RtpcHandle rtpc = amplitude_refs::resolve_rtpc(*ref.ptr())) {
		rtpc->SetValue(p_value);
	}
}

float Amplitude::get_rtpc(const Variant &p_rtpc) const {
	if (!require_running("get_rtpc")) {
		return 0.0f;
	}
	const Ref<AmplitudeRtpcRef> ref = AmplitudeRtpcRef::from_variant(p_rtpc);
	if (ref.is_null()) {
		return 0.0f;
	}
	const am::RtpcHandle rtpc = amplitude_refs::resolve_rtpc(*ref.ptr());
	return rtpc != nullptr ? static_cast<float>(rtpc->GetValue()) : 0.0f;
}

void Amplitude::reset_rtpc(const Variant &p_rtpc) {
	if (!require_running("reset_rtpc")) {
		return;
	}
	const Ref<AmplitudeRtpcRef> ref = AmplitudeRtpcRef::from_variant(p_rtpc);
	if (ref.is_null()) {
		return;
	}
	if (const am::RtpcHandle rtpc = amplitude_refs::resolve_rtpc(*ref.ptr())) {
		rtpc->Reset();
	}
}

void Amplitude::set_switch_state(const Variant &p_switch, const Variant &p_state) {
	if (!require_running("set_switch_state")) {
		return;
	}
	const Ref<AmplitudeSwitchRef> ref = AmplitudeSwitchRef::from_variant(p_switch);
	if (ref.is_null()) {
		return;
	}
	const am::SwitchHandle handle = amplitude_refs::resolve_switch(*ref.ptr());
	if (handle == nullptr) {
		return;
	}
	if (const am::SwitchState *state = find_switch_state(handle, p_state)) {
		handle->SetState(state->m_id);
	}
}

int64_t Amplitude::get_switch_state(const Variant &p_switch) const {
	if (!require_running("get_switch_state")) {
		return 0;
	}
	const Ref<AmplitudeSwitchRef> ref = AmplitudeSwitchRef::from_variant(p_switch);
	if (ref.is_null()) {
		return 0;
	}
	const am::SwitchHandle handle = amplitude_refs::resolve_switch(*ref.ptr());
	return handle != nullptr ? static_cast<int64_t>(handle->GetState().m_id) : 0;
}

void Amplitude::set_bus_gain(const Variant &p_bus, float p_gain) {
	if (!require_running("set_bus_gain")) {
		return;
	}
	const Ref<AmplitudeBusRef> ref = AmplitudeBusRef::from_variant(p_bus);
	if (ref.is_null()) {
		return;
	}
	if (const am::Bus bus = amplitude_refs::resolve_bus(*ref.ptr()); bus.Valid()) {
		bus.SetGain(p_gain);
	}
}

float Amplitude::get_bus_gain(const Variant &p_bus) const {
	if (!require_running("get_bus_gain")) {
		return 0.0f;
	}
	const Ref<AmplitudeBusRef> ref = AmplitudeBusRef::from_variant(p_bus);
	if (ref.is_null()) {
		return 0.0f;
	}
	const am::Bus bus = amplitude_refs::resolve_bus(*ref.ptr());
	return bus.Valid() ? bus.GetGain() : 0.0f;
}

void Amplitude::fade_bus(const Variant &p_bus, float p_gain, double p_seconds) {
	if (!require_running("fade_bus")) {
		return;
	}
	const Ref<AmplitudeBusRef> ref = AmplitudeBusRef::from_variant(p_bus);
	if (ref.is_null()) {
		return;
	}
	if (const am::Bus bus = amplitude_refs::resolve_bus(*ref.ptr()); bus.Valid()) {
		bus.FadeTo(p_gain, amplitude_godot::to_ms(p_seconds));
	}
}

void Amplitude::set_bus_mute(const Variant &p_bus, bool p_mute) {
	if (!require_running("set_bus_mute")) {
		return;
	}
	const Ref<AmplitudeBusRef> ref = AmplitudeBusRef::from_variant(p_bus);
	if (ref.is_null()) {
		return;
	}
	if (const am::Bus bus = amplitude_refs::resolve_bus(*ref.ptr()); bus.Valid()) {
		bus.SetMute(p_mute);
	}
}

void Amplitude::_on_node_channel_stopped(int64_t p_entity_id) {
	AmplitudeService::get().node_entities().release(static_cast<uint64_t>(p_entity_id));
}

void Amplitude::_on_node_event_finished(bool, int64_t p_entity_id) {
	AmplitudeService::get().node_entities().release(static_cast<uint64_t>(p_entity_id));
}

void Amplitude::_on_event_node_exiting(int64_t p_node_id) {
	Node *node = Object::cast_to<Node>(ObjectDB::get_instance(static_cast<uint64_t>(p_node_id)));
	if (node == nullptr || !AmplitudeService::get().is_running()) {
		return;
	}
	bool owned = false;
	if (const am::Entity *entity = AmplitudeService::get().node_entities().find(node, &owned); entity != nullptr && owned) {
		amEngine->CancelEvents(*entity);
	}
}

String Amplitude::get_file_system_kind() const {
	return String(AmplitudeService::get().file_system_kind());
}

void Amplitude::on_engine_started() {
	ListenerCore::reset_warning();
	emit_signal("engine_started");
}

void Amplitude::on_engine_stopping() {
	emit_signal("engine_stopping");
}

} // namespace godot
