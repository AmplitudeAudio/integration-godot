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
#include "runtime/spatial_runtime.h"
#include "runtime/sdk_time.h"
#include "scene/listener_core.h"
#include "types/amplitude_channel.h"
#include "types/amplitude_event_handle.h"
#include "types/amplitude_refs.h"

#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/classes/node2d.hpp>
#include <godot_cpp/classes/node3d.hpp>
#include <godot_cpp/classes/performance.hpp>
#include <godot_cpp/core/object.hpp>
#include <godot_cpp/variant/callable_method_pointer.hpp>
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
	service.set_device_listener([this](int notification, const std::string &device_name) {
		emit_signal("device_changed", notification, String::utf8(device_name.c_str()));
	});
}

Amplitude::~Amplitude() {
	AmplitudeService &service = AmplitudeService::get();
	service.set_bank_listeners({}, {});
	service.set_device_listener({});
	service.unregister_client(this);
	if (singleton == this) {
		singleton = nullptr;
	}
}

void Amplitude::_bind_methods() {
	ClassDB::bind_method(D_METHOD("is_running"), &Amplitude::is_running);
	ClassDB::bind_method(D_METHOD("_get_spatial_stats_for_tests"), &Amplitude::get_spatial_stats_for_tests);
	ClassDB::bind_method(D_METHOD("_get_orphan_spatial_states_for_tests"), &Amplitude::get_orphan_spatial_states_for_tests);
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
	ClassDB::bind_method(D_METHOD("get_audio_clock"), &Amplitude::get_audio_clock);
	ClassDB::bind_method(D_METHOD("get_audio_clock_rate"), &Amplitude::get_audio_clock_rate);

	ClassDB::bind_method(D_METHOD("has_listener"), &Amplitude::has_listener);

	ClassDB::bind_method(D_METHOD("get_file_system_kind"), &Amplitude::get_file_system_kind);
	ClassDB::bind_method(D_METHOD("is_plugin_registered", "name"), &Amplitude::is_plugin_registered);

	ClassDB::bind_method(D_METHOD("play", "sound", "position", "gain"), &Amplitude::play, DEFVAL(Variant()), DEFVAL(1.0f));
	ClassDB::bind_method(D_METHOD("play_on", "sound", "node", "gain"), &Amplitude::play_on, DEFVAL(1.0f));
	ClassDB::bind_method(D_METHOD("trigger_event", "event", "node"), &Amplitude::trigger_event, DEFVAL(Variant()));
	ClassDB::bind_method(D_METHOD("cancel_events", "node"), &Amplitude::cancel_events);
	ClassDB::bind_method(D_METHOD("cancel_all_events"), &Amplitude::cancel_all_events);

	ClassDB::bind_method(D_METHOD("set_rtpc", "rtpc", "value"), &Amplitude::set_rtpc);
	ClassDB::bind_method(D_METHOD("get_rtpc", "rtpc"), &Amplitude::get_rtpc);
	ClassDB::bind_method(D_METHOD("reset_rtpc", "rtpc"), &Amplitude::reset_rtpc);
	ClassDB::bind_method(D_METHOD("get_rtpc_min", "rtpc"), &Amplitude::get_rtpc_min);
	ClassDB::bind_method(D_METHOD("get_rtpc_max", "rtpc"), &Amplitude::get_rtpc_max);
	ClassDB::bind_method(D_METHOD("get_rtpc_default", "rtpc"), &Amplitude::get_rtpc_default);
	ClassDB::bind_method(D_METHOD("set_switch_state", "switch", "state"), &Amplitude::set_switch_state);
	ClassDB::bind_method(D_METHOD("get_switch_state", "switch"), &Amplitude::get_switch_state);
	ClassDB::bind_method(D_METHOD("set_bus_gain", "bus", "gain"), &Amplitude::set_bus_gain);
	ClassDB::bind_method(D_METHOD("get_bus_gain", "bus"), &Amplitude::get_bus_gain);
	ClassDB::bind_method(D_METHOD("get_bus_final_gain", "bus"), &Amplitude::get_bus_final_gain);
	ClassDB::bind_method(D_METHOD("fade_bus", "bus", "gain", "seconds"), &Amplitude::fade_bus);
	ClassDB::bind_method(D_METHOD("set_bus_mute", "bus", "mute"), &Amplitude::set_bus_mute);
	ClassDB::bind_method(D_METHOD("is_bus_muted", "bus"), &Amplitude::is_bus_muted);

	ClassDB::bind_method(D_METHOD("get_sdk_info"), &Amplitude::get_sdk_info);
	ClassDB::bind_method(D_METHOD("get_output_device"), &Amplitude::get_output_device);

	BIND_ENUM_CONSTANT(DEVICE_OPENED);
	BIND_ENUM_CONSTANT(DEVICE_STARTED);
	BIND_ENUM_CONSTANT(DEVICE_REROUTED);
	BIND_ENUM_CONSTANT(DEVICE_STOPPED);
	BIND_ENUM_CONSTANT(DEVICE_CLOSED);

	ADD_SIGNAL(MethodInfo("device_changed",
			PropertyInfo(Variant::INT, "notification", PROPERTY_HINT_NONE, "", PROPERTY_USAGE_DEFAULT | PROPERTY_USAGE_CLASS_IS_ENUM, "Amplitude.DeviceNotification"),
			PropertyInfo(Variant::STRING, "device_name")));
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

Dictionary Amplitude::get_spatial_stats_for_tests() const {
	return AmplitudeService::get().spatial().stats();
}

Array Amplitude::get_orphan_spatial_states_for_tests() const {
	return AmplitudeService::get().node_entities().adopted_spatial_states();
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

int64_t Amplitude::get_audio_clock() const {
	return require_running("get_audio_clock") ? static_cast<int64_t>(amEngine->GetAudioClock()) : 0;
}

int64_t Amplitude::get_audio_clock_rate() const {
	return require_running("get_audio_clock_rate") ? static_cast<int64_t>(amEngine->GetAudioClockRate()) : 0;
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

/// play_on / trigger_event need a Node2D or Node3D inside the tree: its transform places the hidden entity.
bool check_spatial_node(Node *p_node, const char *p_method) {
	if (p_node == nullptr || !p_node->is_inside_tree() || (Object::cast_to<Node2D>(p_node) == nullptr && Object::cast_to<Node3D>(p_node) == nullptr)) {
		UtilityFunctions::push_error(String("[Amplitude] ") + p_method + "() needs a Node2D or Node3D that is inside the scene tree");
		return false;
	}
	return true;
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

/// The engine's object counts, in the Monitors tab of the debugger. They exist only while the engine runs.
struct Monitor {
	const char *id;
	int64_t (*count)();
};

int64_t count_entities() { return amEngine->GetActiveEntitiesCount(); }
int64_t count_listeners() { return amEngine->GetActiveListenersCount(); }
int64_t count_rooms() { return amEngine->GetActiveRoomsCount(); }
int64_t count_environments() { return amEngine->GetActiveEnvironmentsCount(); }

constexpr Monitor kMonitors[] = {
	{ "Amplitude/Entities", &count_entities },
	{ "Amplitude/Listeners", &count_listeners },
	{ "Amplitude/Rooms", &count_rooms },
	{ "Amplitude/Environments", &count_environments },
};

/// The RTPC of a script argument; null when it does not resolve (the error is already logged).
am::RtpcHandle find_rtpc(const Variant &p_rtpc) {
	const Ref<AmplitudeRtpcRef> ref = AmplitudeRtpcRef::from_variant(p_rtpc);
	return ref.is_valid() ? amplitude_refs::resolve_rtpc(*ref.ptr()) : nullptr;
}

/// The bus of a script argument; invalid when it does not resolve (the error is already logged).
am::Bus find_bus(const Variant &p_bus) {
	const Ref<AmplitudeBusRef> ref = AmplitudeBusRef::from_variant(p_bus);
	return ref.is_valid() ? amplitude_refs::resolve_bus(*ref.ptr()) : am::Bus();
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
	// null: the global entity (origin). A position gets a temporary hidden entity there, so Entity-scope assets work
	// too; it is released when the channel delivers Stop.
	NodeEntityRegistry::Lease lease;
	const am::Entity &entity = position.spatial ? service.node_entities().acquire_at(position.point, &lease) : service.global_entity();
	if (position.spatial && lease.id == 0) {
		// The hidden-entity pool is exhausted (error already logged): play at the position with World-scope
		// behaviour rather than at the origin of the global entity.
		return finish_play(amEngine->Play(id, amplitude_godot::to_am_position(position.point, service.config().units_per_meter), p_gain), 0, "play");
	}
	return finish_play(amEngine->Play(id, entity, p_gain), lease.id, "play");
}

Ref<AmplitudeChannel> Amplitude::play_on(const Variant &p_sound, Node *p_node, float p_gain) {
	if (!require_running("play_on")) {
		return Ref<AmplitudeChannel>();
	}
	const Ref<AmplitudeSoundObjectRef> sound = AmplitudeSoundObjectRef::from_variant(p_sound);
	if (sound.is_null() || !check_spatial_node(p_node, "play_on")) {
		return Ref<AmplitudeChannel>();
	}
	const am::AmObjectID id = static_cast<am::AmObjectID>(amplitude_refs::resolve_sound_object(*sound.ptr()));
	if (id == 0) {
		return Ref<AmplitudeChannel>();
	}
	ListenerCore::warn_if_none();
	NodeEntityRegistry::Lease lease;
	// Resolved now, never cached: the node's entity can change or disappear between calls.
	const am::Entity &entity = AmplitudeService::get().node_entities().acquire(p_node, &lease);
	return finish_play(amEngine->Play(id, entity, p_gain), lease.id, "play_on");
}

Ref<AmplitudeChannel> Amplitude::finish_play(const am::Channel &p_channel, uint64_t p_lease, const char *p_method) {
	NodeEntityRegistry &registry = AmplitudeService::get().node_entities();
	Ref<AmplitudeChannel> handle = AmplitudeChannel::wrap(p_channel);
	if (!p_channel.Valid() || handle.is_null()) {
		UtilityFunctions::push_warning(String("[Amplitude] ") + p_method + "(): the engine did not start the sound (no free voice?)");
		registry.release(p_lease);
		return Ref<AmplitudeChannel>();
	}
	// The hidden entity is released from the SDK's own Stop callback, whether or not the script keeps the handle.
	registry.track_channel(p_lease, p_channel);
	return handle;
}

Ref<AmplitudeEventHandle> Amplitude::trigger_event(const Variant &p_event, Node *p_node) {
	if (!require_running("trigger_event")) {
		return Ref<AmplitudeEventHandle>();
	}
	const Ref<AmplitudeEventRef> event = AmplitudeEventRef::from_variant(p_event);
	if (event.is_null() || (p_node != nullptr && !check_spatial_node(p_node, "trigger_event"))) {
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
	const am::EventCanceler canceler = amEngine->Trigger(event_handle, entity);
	Ref<AmplitudeEventHandle> handle = AmplitudeEventHandle::wrap(canceler);
	if (handle.is_null()) {
		UtilityFunctions::push_warning("[Amplitude] trigger_event(): the engine did not trigger the event");
		service.node_entities().release(lease.id);
		return handle;
	}
	// The registry releases the entity once the event is over, even when the script drops the handle.
	service.node_entities().track_event(lease.id, canceler);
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
	// Cancels every event running on the node's entity: under a shared AmplitudeEntity that includes the events of its
	// other users and of Amplitude event nodes.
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
	if (const am::RtpcHandle rtpc = find_rtpc(p_rtpc)) {
		rtpc->SetValue(p_value);
	}
}

float Amplitude::get_rtpc(const Variant &p_rtpc) const {
	const am::RtpcHandle rtpc = require_running("get_rtpc") ? find_rtpc(p_rtpc) : nullptr;
	return rtpc != nullptr ? static_cast<float>(rtpc->GetValue()) : 0.0f;
}

void Amplitude::reset_rtpc(const Variant &p_rtpc) {
	if (!require_running("reset_rtpc")) {
		return;
	}
	if (const am::RtpcHandle rtpc = find_rtpc(p_rtpc)) {
		rtpc->Reset();
	}
}

float Amplitude::get_rtpc_min(const Variant &p_rtpc) const {
	const am::RtpcHandle rtpc = require_running("get_rtpc_min") ? find_rtpc(p_rtpc) : nullptr;
	return rtpc != nullptr ? static_cast<float>(rtpc->GetMinValue()) : 0.0f;
}

float Amplitude::get_rtpc_max(const Variant &p_rtpc) const {
	const am::RtpcHandle rtpc = require_running("get_rtpc_max") ? find_rtpc(p_rtpc) : nullptr;
	return rtpc != nullptr ? static_cast<float>(rtpc->GetMaxValue()) : 0.0f;
}

float Amplitude::get_rtpc_default(const Variant &p_rtpc) const {
	const am::RtpcHandle rtpc = require_running("get_rtpc_default") ? find_rtpc(p_rtpc) : nullptr;
	return rtpc != nullptr ? static_cast<float>(rtpc->GetDefaultValue()) : 0.0f;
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
	if (const am::Bus bus = find_bus(p_bus); bus.Valid()) {
		bus.SetGain(p_gain);
	}
}

float Amplitude::get_bus_gain(const Variant &p_bus) const {
	const am::Bus bus = require_running("get_bus_gain") ? find_bus(p_bus) : am::Bus();
	return bus.Valid() ? bus.GetGain() : 0.0f;
}

float Amplitude::get_bus_final_gain(const Variant &p_bus) const {
	const am::Bus bus = require_running("get_bus_final_gain") ? find_bus(p_bus) : am::Bus();
	return bus.Valid() ? bus.GetFinalGain() : 0.0f;
}

void Amplitude::fade_bus(const Variant &p_bus, float p_gain, double p_seconds) {
	if (!require_running("fade_bus")) {
		return;
	}
	if (const am::Bus bus = find_bus(p_bus); bus.Valid()) {
		bus.FadeTo(p_gain, amplitude_godot::to_ms(p_seconds));
	}
}

void Amplitude::set_bus_mute(const Variant &p_bus, bool p_mute) {
	if (!require_running("set_bus_mute")) {
		return;
	}
	if (const am::Bus bus = find_bus(p_bus); bus.Valid()) {
		bus.SetMute(p_mute);
	}
}

bool Amplitude::is_bus_muted(const Variant &p_bus) const {
	const am::Bus bus = require_running("is_bus_muted") ? find_bus(p_bus) : am::Bus();
	return bus.Valid() && bus.IsMuted();
}

String Amplitude::get_file_system_kind() const {
	return String(AmplitudeService::get().file_system_kind());
}

Dictionary Amplitude::get_sdk_info() const {
	const am::AmVersion &version = am::GetVersion();
	Dictionary info;
	info["version"] = vformat("%d.%d.%d", version.major, version.minor, version.revision);
	info["build"] = String::utf8(version.build.c_str());
	return info;
}

Dictionary Amplitude::get_output_device() const {
	Dictionary info;
	if (!AmplitudeService::get().is_running()) {
		return info;
	}
	const std::shared_ptr<am::Driver> driver = amEngine->GetDriver();
	if (driver == nullptr) {
		return info;
	}
	info["name"] = String::utf8(driver->GetDeviceDescription().mDeviceName.c_str());
	info["driver"] = String::utf8(driver->GetName().c_str());
	// What the mixer renders, which is what the device gets: the null driver describes no device of its own.
	info["sample_rate"] = static_cast<int64_t>(amEngine->GetAudioClockRate());
	info["channels"] = static_cast<int64_t>(amEngine->GetOutputLayout().GetChannelCount());
	return info;
}

bool Amplitude::is_plugin_registered(const String &p_name) const {
	return AmplitudeService::get().is_running() && am::Engine::IsPluginRegistered(to_std(p_name));
}

void Amplitude::on_engine_started() {
	ListenerCore::reset_warning();
	// A new session warns again about calls made while it is stopped.
	_warned.clear();
	for (const Monitor &monitor : kMonitors) {
		Performance::get_singleton()->add_custom_monitor(monitor.id, callable_mp_static(monitor.count));
	}
	emit_signal("engine_started");
}

void Amplitude::on_engine_stopping() {
	for (const Monitor &monitor : kMonitors) {
		Performance::get_singleton()->remove_custom_monitor(monitor.id);
	}
	emit_signal("engine_stopping");
}

} // namespace godot
