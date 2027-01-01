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

#include "types/amplitude_refs.h"

#include "io/string_utils.h"
#include "runtime/amplitude_service.h"

#include <godot_cpp/variant/utility_functions.hpp>

using namespace SparkyStudios::Audio::Amplitude;
using amplitude_godot::AmplitudeService;
using amplitude_godot::choose_lookup;
using amplitude_godot::Playable;
using amplitude_godot::RefKey;
using amplitude_godot::ResolveVia;

namespace godot {

namespace {

// godot::Engine would otherwise shadow the SDK engine type.
using AmEngine = SparkyStudios::Audio::Amplitude::Engine;

std::string to_std(const String &p_string) {
	const CharString utf8 = p_string.utf8();
	return std::string(utf8.get_data(), static_cast<size_t>(utf8.length()));
}

/// Builds a typed reference from a Variant: the typed resource itself, a String/StringName (name)
/// or an int (id). Anything else is an error.
template <typename T>
Ref<T> make_ref_from_variant(const Variant &p_value, const char *p_kind) {
	switch (p_value.get_type()) {
		case Variant::OBJECT: {
			Ref<T> ref = Object::cast_to<T>(static_cast<Object *>(p_value));
			if (ref.is_valid()) {
				return ref;
			}
			break;
		}
		case Variant::STRING:
		case Variant::STRING_NAME: {
			Ref<T> ref;
			ref.instantiate();
			ref->set_name(String(p_value));
			// A name passed to the singleton is the intended way to call it: no per-call nudge.
			ref->suppress_name_fallback_warning();
			return ref;
		}
		case Variant::INT: {
			const int64_t id = static_cast<int64_t>(p_value);
			if (id < 0) {
				// SDK ids are unsigned: a negative int can never name an asset.
				UtilityFunctions::push_error(String("[Amplitude] ") + p_kind + " id must not be negative, got: " + String::num_int64(id));
				return Ref<T>();
			}
			Ref<T> ref;
			ref.instantiate();
			ref->set_id(id);
			return ref;
		}
		default:
			break;
	}
	UtilityFunctions::push_error(String("[Amplitude] expected a ") + p_kind + " reference, a name (String) or an id (int), got: " + Variant::get_type_name(p_value.get_type()));
	return Ref<T>();
}

const AmEngine *engine_or_null() {
	return AmplitudeService::get().is_running() ? AmEngine::GetInstance() : nullptr;
}

/// Quiet lookups: they return an invalid handle and never log.
AmSoundID lookup_sound_object(const AmEngine &p_engine, const RefKey &p_key) {
	if (choose_lookup(p_key) == ResolveVia::Id) {
		if (SoundHandle h = p_engine.GetSoundHandle(p_key.id)) {
			return h->GetId();
		}
		if (CollectionHandle h = p_engine.GetCollectionHandle(p_key.id)) {
			return h->GetId();
		}
		if (SwitchContainerHandle h = p_engine.GetSwitchContainerHandle(p_key.id)) {
			return h->GetId();
		}
	} else if (choose_lookup(p_key) == ResolveVia::Name) {
		if (SoundHandle h = p_engine.GetSoundHandle(p_key.name)) {
			return h->GetId();
		}
		if (CollectionHandle h = p_engine.GetCollectionHandle(p_key.name)) {
			return h->GetId();
		}
		if (SwitchContainerHandle h = p_engine.GetSwitchContainerHandle(p_key.name)) {
			return h->GetId();
		}
	}
	return 0;
}

EventHandle lookup_event(const AmEngine &p_engine, const RefKey &p_key) {
	switch (choose_lookup(p_key)) {
		case ResolveVia::Id:
			return p_engine.GetEventHandle(p_key.id);
		case ResolveVia::Name:
			return p_engine.GetEventHandle(p_key.name);
		default:
			return nullptr;
	}
}

RtpcHandle lookup_rtpc(const AmEngine &p_engine, const RefKey &p_key) {
	switch (choose_lookup(p_key)) {
		case ResolveVia::Id:
			return p_engine.GetRtpcHandle(p_key.id);
		case ResolveVia::Name:
			return p_engine.GetRtpcHandle(p_key.name);
		default:
			return nullptr;
	}
}

SwitchHandle lookup_switch(const AmEngine &p_engine, const RefKey &p_key) {
	switch (choose_lookup(p_key)) {
		case ResolveVia::Id:
			return p_engine.GetSwitchHandle(p_key.id);
		case ResolveVia::Name:
			return p_engine.GetSwitchHandle(p_key.name);
		default:
			return nullptr;
	}
}

Bus lookup_bus(const AmEngine &p_engine, const RefKey &p_key) {
	switch (choose_lookup(p_key)) {
		case ResolveVia::Id:
			return p_engine.FindBus(p_key.id);
		case ResolveVia::Name:
			return p_engine.FindBus(p_key.name);
		default:
			return Bus();
	}
}

EffectHandle lookup_effect(const AmEngine &p_engine, const RefKey &p_key) {
	switch (choose_lookup(p_key)) {
		case ResolveVia::Id:
			return p_engine.GetEffectHandle(p_key.id);
		case ResolveVia::Name:
			return p_engine.GetEffectHandle(p_key.name);
		default:
			return nullptr;
	}
}

String describe(const RefKey &p_key) {
	return p_key.id != 0 ? String::num_uint64(p_key.id) : String::utf8(p_key.name.c_str());
}

/// Shared resolve flow: warn when stopped, warn once on name fallback, error when unknown.
template <typename Handle, typename Lookup, typename IsValid>
Handle resolve_with(const AmplitudeRef &p_ref, const char *p_kind, Handle p_invalid, Lookup p_lookup, IsValid p_is_valid, bool p_quiet = false) {
	const RefKey key = p_ref.get_key();
	// An unset reference is a scripting mistake whatever the engine state, so it errors before the running check
	// (which only warns): the user must fix the reference, not start the engine.
	if (choose_lookup(key) == ResolveVia::Invalid) {
		UtilityFunctions::push_error(String("[Amplitude] unknown ") + p_kind + ": reference has neither an id nor a name");
		return p_invalid;
	}
	const AmEngine *engine = engine_or_null();
	if (engine == nullptr) {
		UtilityFunctions::push_warning(String("[Amplitude] cannot resolve ") + p_kind + " " + describe(key) + ": the engine is not running");
		return p_invalid;
	}
	if (amplitude_godot::should_warn_name_fallback(key) && p_ref.should_warn_name_fallback_once()) {
		UtilityFunctions::push_warning(String("[Amplitude] ") + p_kind + " \"" + describe(key) + "\" is resolved by name: set its id so it survives renames");
	}
	Handle handle = p_lookup(*engine, key);
	if (!p_is_valid(handle)) {
		if (!p_quiet) {
			UtilityFunctions::push_error(String("[Amplitude] unknown ") + p_kind + ": " + describe(key));
		}
		return p_invalid;
	}
	return handle;
}

/// Quiet validity: engine running -> asset lookup; otherwise the reference shape only.
template <typename Lookup, typename IsValid>
bool quiet_valid(const AmplitudeRef &p_ref, Lookup p_lookup, IsValid p_is_valid) {
	const RefKey key = p_ref.get_key();
	if (choose_lookup(key) == ResolveVia::Invalid) {
		return false;
	}
	const AmEngine *engine = engine_or_null();
	return engine == nullptr || p_is_valid(p_lookup(*engine, key));
}

bool non_null(const void *p_handle) {
	return p_handle != nullptr;
}

} // namespace

// AmplitudeRef

void AmplitudeRef::_bind_methods() {
	ClassDB::bind_method(D_METHOD("set_id", "id"), &AmplitudeRef::set_id);
	ClassDB::bind_method(D_METHOD("get_id"), &AmplitudeRef::get_id);
	ClassDB::bind_method(D_METHOD("set_name", "name"), &AmplitudeRef::set_name);
	ClassDB::bind_method(D_METHOD("get_name"), &AmplitudeRef::get_name);
	ClassDB::bind_method(D_METHOD("is_valid"), &AmplitudeRef::is_valid);
	ADD_PROPERTY(PropertyInfo(Variant::INT, "id"), "set_id", "get_id");
	ADD_PROPERTY(PropertyInfo(Variant::STRING, "name"), "set_name", "get_name");
}

void AmplitudeRef::set_id(int64_t p_id) {
	id = p_id;
	name_fallback_warned = false;
	emit_changed();
}

int64_t AmplitudeRef::get_id() const {
	return id;
}

void AmplitudeRef::set_name(const String &p_name) {
	name = p_name;
	name_fallback_warned = false;
	emit_changed();
}

String AmplitudeRef::get_name() const {
	return name;
}

bool AmplitudeRef::is_valid() const {
	return choose_lookup(get_key()) != ResolveVia::Invalid;
}

RefKey AmplitudeRef::get_key() const {
	return RefKey{ static_cast<uint64_t>(id), to_std(name) };
}

bool AmplitudeRef::should_warn_name_fallback_once() const {
	if (name_fallback_warned) {
		return false;
	}
	name_fallback_warned = true;
	return true;
}

// AmplitudeSoundObjectRef

void AmplitudeSoundObjectRef::_bind_methods() {
	ClassDB::bind_static_method("AmplitudeSoundObjectRef", D_METHOD("from_value", "value"), &AmplitudeSoundObjectRef::from_value);
}

bool AmplitudeSoundObjectRef::is_valid() const {
	return quiet_valid(*this, lookup_sound_object, [](AmSoundID p_id) { return p_id != 0; });
}

Ref<AmplitudeSoundObjectRef> AmplitudeSoundObjectRef::from_variant(const Variant &p_value) {
	return make_ref_from_variant<AmplitudeSoundObjectRef>(p_value, "sound object");
}

Ref<AmplitudeSoundObjectRef> AmplitudeSoundObjectRef::from_value(const Variant &p_value) {
	return from_variant(p_value);
}

// AmplitudeEventRef

void AmplitudeEventRef::_bind_methods() {
	ClassDB::bind_static_method("AmplitudeEventRef", D_METHOD("from_value", "value"), &AmplitudeEventRef::from_value);
}

bool AmplitudeEventRef::is_valid() const {
	return quiet_valid(*this, lookup_event, non_null);
}

Ref<AmplitudeEventRef> AmplitudeEventRef::from_variant(const Variant &p_value) {
	return make_ref_from_variant<AmplitudeEventRef>(p_value, "event");
}

Ref<AmplitudeEventRef> AmplitudeEventRef::from_value(const Variant &p_value) {
	return from_variant(p_value);
}

// AmplitudeEffectRef

void AmplitudeEffectRef::_bind_methods() {
	ClassDB::bind_static_method("AmplitudeEffectRef", D_METHOD("from_value", "value"), &AmplitudeEffectRef::from_value);
}

bool AmplitudeEffectRef::is_valid() const {
	return quiet_valid(*this, lookup_effect, non_null);
}

Ref<AmplitudeEffectRef> AmplitudeEffectRef::from_variant(const Variant &p_value) {
	return make_ref_from_variant<AmplitudeEffectRef>(p_value, "effect");
}

Ref<AmplitudeEffectRef> AmplitudeEffectRef::from_value(const Variant &p_value) {
	return from_variant(p_value);
}

// AmplitudeRtpcRef

void AmplitudeRtpcRef::_bind_methods() {
	ClassDB::bind_static_method("AmplitudeRtpcRef", D_METHOD("from_value", "value"), &AmplitudeRtpcRef::from_value);
}

bool AmplitudeRtpcRef::is_valid() const {
	return quiet_valid(*this, lookup_rtpc, non_null);
}

Ref<AmplitudeRtpcRef> AmplitudeRtpcRef::from_variant(const Variant &p_value) {
	return make_ref_from_variant<AmplitudeRtpcRef>(p_value, "RTPC");
}

Ref<AmplitudeRtpcRef> AmplitudeRtpcRef::from_value(const Variant &p_value) {
	return from_variant(p_value);
}

// AmplitudeSwitchRef

void AmplitudeSwitchRef::_bind_methods() {
	ClassDB::bind_method(D_METHOD("set_state_id", "state_id"), &AmplitudeSwitchRef::set_state_id);
	ClassDB::bind_method(D_METHOD("get_state_id"), &AmplitudeSwitchRef::get_state_id);
	ClassDB::bind_method(D_METHOD("set_state_name", "state_name"), &AmplitudeSwitchRef::set_state_name);
	ClassDB::bind_method(D_METHOD("get_state_name"), &AmplitudeSwitchRef::get_state_name);
	ADD_PROPERTY(PropertyInfo(Variant::INT, "state_id"), "set_state_id", "get_state_id");
	ADD_PROPERTY(PropertyInfo(Variant::STRING, "state_name"), "set_state_name", "get_state_name");
	ClassDB::bind_static_method("AmplitudeSwitchRef", D_METHOD("from_value", "value"), &AmplitudeSwitchRef::from_value);
}

void AmplitudeSwitchRef::set_state_id(int64_t p_id) {
	state_id = p_id;
}

int64_t AmplitudeSwitchRef::get_state_id() const {
	return state_id;
}

void AmplitudeSwitchRef::set_state_name(const String &p_name) {
	state_name = p_name;
}

String AmplitudeSwitchRef::get_state_name() const {
	return state_name;
}

bool AmplitudeSwitchRef::is_valid() const {
	return quiet_valid(*this, lookup_switch, non_null);
}

Ref<AmplitudeSwitchRef> AmplitudeSwitchRef::from_variant(const Variant &p_value) {
	return make_ref_from_variant<AmplitudeSwitchRef>(p_value, "switch");
}

Ref<AmplitudeSwitchRef> AmplitudeSwitchRef::from_value(const Variant &p_value) {
	return from_variant(p_value);
}

// AmplitudeBusRef

void AmplitudeBusRef::_bind_methods() {
	ClassDB::bind_static_method("AmplitudeBusRef", D_METHOD("from_value", "value"), &AmplitudeBusRef::from_value);
}

bool AmplitudeBusRef::is_valid() const {
	return quiet_valid(*this, lookup_bus, [](const Bus &p_bus) { return p_bus.Valid(); });
}

Ref<AmplitudeBusRef> AmplitudeBusRef::from_variant(const Variant &p_value) {
	return make_ref_from_variant<AmplitudeBusRef>(p_value, "bus");
}

Ref<AmplitudeBusRef> AmplitudeBusRef::from_value(const Variant &p_value) {
	return from_variant(p_value);
}

// AmplitudeSoundBankRef

void AmplitudeSoundBankRef::_bind_methods() {
	ClassDB::bind_method(D_METHOD("set_file", "file"), &AmplitudeSoundBankRef::set_file);
	ClassDB::bind_method(D_METHOD("get_file"), &AmplitudeSoundBankRef::get_file);
	ADD_PROPERTY(PropertyInfo(Variant::STRING, "file"), "set_file", "get_file");
	ClassDB::bind_static_method("AmplitudeSoundBankRef", D_METHOD("from_value", "value"), &AmplitudeSoundBankRef::from_value);
}

void AmplitudeSoundBankRef::_validate_property(PropertyInfo &p_property) const {
	// A bank is identified by its file name only: hide the inherited id/name.
	if (p_property.name == StringName("id") || p_property.name == StringName("name")) {
		p_property.usage = PROPERTY_USAGE_NONE;
	}
}

void AmplitudeSoundBankRef::set_file(const String &p_file) {
	file = p_file;
	emit_changed();
}

String AmplitudeSoundBankRef::get_file() const {
	return file;
}

bool AmplitudeSoundBankRef::is_valid() const {
	return !file.is_empty() && !file.begins_with("res://");
}

RefKey AmplitudeSoundBankRef::get_key() const {
	return RefKey{ 0, to_std(file) };
}

Ref<AmplitudeSoundBankRef> AmplitudeSoundBankRef::from_variant(const Variant &p_value) {
	if (p_value.get_type() == Variant::STRING || p_value.get_type() == Variant::STRING_NAME) {
		Ref<AmplitudeSoundBankRef> ref;
		ref.instantiate();
		ref->set_file(String(p_value));
		return ref;
	}
	if (p_value.get_type() == Variant::OBJECT) {
		Ref<AmplitudeSoundBankRef> ref = Object::cast_to<AmplitudeSoundBankRef>(static_cast<Object *>(p_value));
		if (ref.is_valid()) {
			return ref;
		}
	}
	UtilityFunctions::push_error(String("[Amplitude] expected a sound bank reference or a bank file name (String), got: ") + Variant::get_type_name(p_value.get_type()));
	return Ref<AmplitudeSoundBankRef>();
}

Ref<AmplitudeSoundBankRef> AmplitudeSoundBankRef::from_value(const Variant &p_value) {
	return from_variant(p_value);
}

// Resolvers

namespace amplitude_refs {

AmSoundID resolve_sound_object(const AmplitudeSoundObjectRef &p_ref) {
	return resolve_with<AmSoundID>(p_ref, "sound object", 0, lookup_sound_object, [](AmSoundID p_id) { return p_id != 0; });
}

EventHandle resolve_event(const AmplitudeEventRef &p_ref) {
	return resolve_with<EventHandle>(p_ref, "event", nullptr, lookup_event, non_null);
}

bool may_be_loading(const AmplitudeSoundObjectRef &p_ref) {
	const AmEngine *engine = engine_or_null();
	return AmplitudeService::get().banks().may_be_loading(Playable::Sound, engine != nullptr ? lookup_sound_object(*engine, p_ref.get_key()) : 0);
}

bool may_be_loading(const AmplitudeEventRef &p_ref) {
	const AmEngine *engine = engine_or_null();
	const EventHandle event = engine != nullptr ? lookup_event(*engine, p_ref.get_key()) : nullptr;
	return AmplitudeService::get().banks().may_be_loading(Playable::Event, event != nullptr ? event->GetId() : 0);
}

EffectHandle resolve_effect(const AmplitudeEffectRef &p_ref, bool p_quiet) {
	return resolve_with<EffectHandle>(p_ref, "effect", nullptr, lookup_effect, non_null, p_quiet);
}

RtpcHandle resolve_rtpc(const AmplitudeRtpcRef &p_ref) {
	return resolve_with<RtpcHandle>(p_ref, "RTPC", nullptr, lookup_rtpc, non_null);
}

SwitchHandle resolve_switch(const AmplitudeSwitchRef &p_ref) {
	return resolve_with<SwitchHandle>(p_ref, "switch", nullptr, lookup_switch, non_null);
}

Bus resolve_bus(const AmplitudeBusRef &p_ref) {
	return resolve_with<Bus>(p_ref, "bus", Bus(), lookup_bus, [](const Bus &p_bus) { return p_bus.Valid(); });
}

String resolve_bank_file(const Ref<AmplitudeSoundBankRef> &p_ref) {
	const String file = p_ref.is_valid() ? p_ref->get_file() : String();
	if (file.is_empty()) {
		UtilityFunctions::push_error("[Amplitude] sound bank file name is empty");
		return String();
	}
	if (file.begins_with("res://")) {
		UtilityFunctions::push_error(String("[Amplitude] sound bank file must be relative to the build folder: ") + file);
		return String();
	}
	return file;
}

} // namespace amplitude_refs

} // namespace godot
