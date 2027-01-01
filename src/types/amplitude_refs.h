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

#pragma once

#include "types/reference_resolver.h"

#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/classes/resource.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/variant.hpp>

#include <SparkyStudios/Audio/Amplitude/Amplitude.h>

namespace godot {

/// Base of the typed references to Amplitude assets. A reference stores the asset id (stable,
/// unique) and its name. The id is exposed as a Godot int (64-bit signed); the SDK ids are
/// unsigned 64-bit but fit in 63 bits in practice, so it is stored as uint64_t and converted
/// with static_cast. With id 0 and a non-empty name, lookups fall back to the name (one warning).
class AmplitudeRef : public Resource {
	GDCLASS(AmplitudeRef, Resource)

	int64_t id = 0;
	String name;
	mutable bool name_fallback_warned = false;

protected:
	static void _bind_methods();

public:
	void set_id(int64_t p_id);
	int64_t get_id() const;
	void set_name(const String &p_name);
	String get_name() const;

	/// Quiet validity check (never logs). When the engine is running the asset is looked up in
	/// the loaded banks; otherwise it only checks that the reference has an id or a name.
	virtual bool is_valid() const;
	virtual amplitude_godot::RefKey get_key() const;

	/// True once per instance when the reference is resolved by name only.
	bool should_warn_name_fallback_once() const;
	/// Marks the name fallback as already announced: a reference built from a String argument is not a stored
	/// reference to fix, so it never nudges.
	void suppress_name_fallback_warning() const { name_fallback_warned = true; }
};

class AmplitudeSoundObjectRef : public AmplitudeRef {
	GDCLASS(AmplitudeSoundObjectRef, AmplitudeRef)

protected:
	static void _bind_methods();

public:
	bool is_valid() const override;
	static Ref<AmplitudeSoundObjectRef> from_variant(const Variant &p_value);
	static Ref<AmplitudeSoundObjectRef> from_value(const Variant &p_value);
};

class AmplitudeEventRef : public AmplitudeRef {
	GDCLASS(AmplitudeEventRef, AmplitudeRef)

protected:
	static void _bind_methods();

public:
	bool is_valid() const override;
	static Ref<AmplitudeEventRef> from_variant(const Variant &p_value);
	static Ref<AmplitudeEventRef> from_value(const Variant &p_value);
};

class AmplitudeEffectRef : public AmplitudeRef {
	GDCLASS(AmplitudeEffectRef, AmplitudeRef)

protected:
	static void _bind_methods();

public:
	bool is_valid() const override;
	static Ref<AmplitudeEffectRef> from_variant(const Variant &p_value);
	static Ref<AmplitudeEffectRef> from_value(const Variant &p_value);
};

class AmplitudeRtpcRef : public AmplitudeRef {
	GDCLASS(AmplitudeRtpcRef, AmplitudeRef)

protected:
	static void _bind_methods();

public:
	bool is_valid() const override;
	static Ref<AmplitudeRtpcRef> from_variant(const Variant &p_value);
	static Ref<AmplitudeRtpcRef> from_value(const Variant &p_value);
};

class AmplitudeSwitchRef : public AmplitudeRef {
	GDCLASS(AmplitudeSwitchRef, AmplitudeRef)

	int64_t state_id = 0;
	String state_name;

protected:
	static void _bind_methods();

public:
	void set_state_id(int64_t p_id);
	int64_t get_state_id() const;
	void set_state_name(const String &p_name);
	String get_state_name() const;

	bool is_valid() const override;
	static Ref<AmplitudeSwitchRef> from_variant(const Variant &p_value);
	static Ref<AmplitudeSwitchRef> from_value(const Variant &p_value);
};

class AmplitudeBusRef : public AmplitudeRef {
	GDCLASS(AmplitudeBusRef, AmplitudeRef)

protected:
	static void _bind_methods();

public:
	bool is_valid() const override;
	static Ref<AmplitudeBusRef> from_variant(const Variant &p_value);
	static Ref<AmplitudeBusRef> from_value(const Variant &p_value);
};

/// Reference to a sound bank by file name (for example "init.ambank"). Loading is checked by the
/// bank API, so is_valid() only checks the file name is non-empty and not a res:// path.
class AmplitudeSoundBankRef : public AmplitudeRef {
	GDCLASS(AmplitudeSoundBankRef, AmplitudeRef)

	String file;

protected:
	static void _bind_methods();
	void _validate_property(PropertyInfo &p_property) const;

public:
	void set_file(const String &p_file);
	String get_file() const;

	bool is_valid() const override;
	amplitude_godot::RefKey get_key() const override;
	static Ref<AmplitudeSoundBankRef> from_variant(const Variant &p_value);
	static Ref<AmplitudeSoundBankRef> from_value(const Variant &p_value);
};

namespace amplitude_refs {

/// Each resolver returns an invalid handle (0 / nullptr / invalid Bus) with one push_error for an
/// unknown asset, and one push_warning when the engine is not running.
SparkyStudios::Audio::Amplitude::AmSoundID resolve_sound_object(const AmplitudeSoundObjectRef &p_ref);
SparkyStudios::Audio::Amplitude::EventHandle resolve_event(const AmplitudeEventRef &p_ref);
/// The files of the sound, or of the sounds of the event, may still be loading. Logs nothing.
bool may_be_loading(const AmplitudeSoundObjectRef &p_ref);
bool may_be_loading(const AmplitudeEventRef &p_ref);
/// With p_quiet true an unknown effect logs nothing (environments poll while a bank loads).
SparkyStudios::Audio::Amplitude::EffectHandle resolve_effect(const AmplitudeEffectRef &p_ref, bool p_quiet);
SparkyStudios::Audio::Amplitude::RtpcHandle resolve_rtpc(const AmplitudeRtpcRef &p_ref);
SparkyStudios::Audio::Amplitude::SwitchHandle resolve_switch(const AmplitudeSwitchRef &p_ref);
SparkyStudios::Audio::Amplitude::Bus resolve_bus(const AmplitudeBusRef &p_ref);

/// The bank file name ready for the bank API. An empty name or a res:// path gives one push_error
/// and an empty string.
String resolve_bank_file(const Ref<AmplitudeSoundBankRef> &p_ref);

} // namespace amplitude_refs

} // namespace godot
