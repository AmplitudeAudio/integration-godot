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

#include "scene/amplitude_sound_bank.h"

#include "amplitude.h"
#include "runtime/amplitude_service.h"
#include "scene/configuration_warnings.h"

#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/variant/callable.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

using namespace godot;
using amplitude_godot::AmplitudeService;

namespace {
std::string to_std(const String &p_string) {
	const CharString utf8 = p_string.utf8();
	return std::string(utf8.get_data(), static_cast<size_t>(utf8.length()));
}
} // namespace

bool AmplitudeSoundBank::holds_reference() const {
	const AmplitudeService &service = AmplitudeService::get();
	return _bank_loaded && service.is_running() && _session == service.session();
}

void AmplitudeSoundBank::forget_stale_reference() {
	if (_bank_loaded && !holds_reference()) {
		_bank_loaded = false;
		_loaded_announced = false;
		_loaded_file = String();
	}
}

void AmplitudeSoundBank::_enter_tree() {
	if (Engine::get_singleton()->is_editor_hint() || _registered) {
		return;
	}
	_registered = true;
	if (_load_on == LOAD_ON_ENTER_TREE) {
		_wanted = true;
	}
	// A running engine calls on_engine_started right away, which loads the wanted bank.
	AmplitudeService::get().register_client(this);
}

void AmplitudeSoundBank::_ready() {
	if (_load_on == LOAD_ON_READY) {
		_wanted = true;
		load_internal(false);
	}
}

void AmplitudeSoundBank::_exit_tree() {
	if (_registered) {
		_registered = false;
		AmplitudeService::get().unregister_client(this);
	}
	if (_unload_on == UNLOAD_ON_EXIT_TREE) {
		_wanted = false;
		release();
	}
}

void AmplitudeSoundBank::on_engine_started() {
	// The registry dropped this node's reference when the engine stopped, if it held one.
	forget_stale_reference();
	if (_wanted && is_inside_tree()) {
		load_internal(false);
	}
}

void AmplitudeSoundBank::on_engine_stopping() {
	// The registry drops every reference on shutdown. The stale reference is forgotten on the next start.
	disconnect_bank_loaded();
	// The bank goes away with the engine: tell the script it is no longer loaded (the restart announces "loaded" again).
	if (_loaded_announced) {
		_loaded_announced = false;
		emit_signal("unloaded");
	}
}

void AmplitudeSoundBank::load() {
	_wanted = true;
	load_internal(true);
}

void AmplitudeSoundBank::load_internal(bool p_explicit) {
	if (Engine::get_singleton()->is_editor_hint()) {
		return;
	}
	if (!AmplitudeService::get().is_running()) {
		if (p_explicit) {
			UtilityFunctions::push_warning("[Amplitude] SoundBank.load() called while the engine is not running: the bank loads at the next start");
		}
		return;
	}
	if (_bank.is_null() || _bank->get_file().is_empty()) {
		if (p_explicit) {
			UtilityFunctions::push_error("[Amplitude] SoundBank has no bank file to load");
		}
		return;
	}
	const String file = amplitude_refs::resolve_bank_file(_bank);
	if (file.is_empty()) {
		return;
	}
	if (holds_reference()) {
		if (file == _loaded_file) {
			return;
		}
		release();
	}
	if (AmplitudeService::get().load_bank(to_std(file)) != OK) {
		return;
	}
	_bank_loaded = true;
	_session = AmplitudeService::get().session();
	_loaded_file = file;
	_loaded_announced = false;

	if (AmplitudeService::get().banks().is_loaded(to_std(file))) {
		announce_loaded();
		return;
	}
	Amplitude *amplitude = Amplitude::get_singleton();
	if (amplitude != nullptr) {
		const Callable callable(this, StringName("_on_bank_loaded"));
		if (!amplitude->is_connected("bank_loaded", callable)) {
			amplitude->connect("bank_loaded", callable);
		}
	}
}

void AmplitudeSoundBank::unload() {
	_wanted = false;
	release();
}

void AmplitudeSoundBank::release() {
	if (!holds_reference()) {
		// Nothing to release: the engine already dropped it, or it was never granted.
		_bank_loaded = false;
		_loaded_announced = false;
		disconnect_bank_loaded();
		return;
	}
	const bool announced = _loaded_announced;
	_bank_loaded = false;
	_loaded_announced = false;
	disconnect_bank_loaded();
	AmplitudeService::get().unload_bank(to_std(_loaded_file));
	if (announced) {
		emit_signal("unloaded");
	}
}

void AmplitudeSoundBank::_on_bank_loaded(const String &p_file) {
	if (!_bank_loaded || _loaded_announced || p_file != _loaded_file || !holds_reference()) {
		return;
	}
	announce_loaded();
}

void AmplitudeSoundBank::announce_loaded() {
	_loaded_announced = true;
	disconnect_bank_loaded();
	emit_signal("loaded");
}

void AmplitudeSoundBank::disconnect_bank_loaded() {
	Amplitude *amplitude = Amplitude::get_singleton();
	if (amplitude == nullptr) {
		return;
	}
	const Callable callable(this, StringName("_on_bank_loaded"));
	if (amplitude->is_connected("bank_loaded", callable)) {
		amplitude->disconnect("bank_loaded", callable);
	}
}

bool AmplitudeSoundBank::is_loaded() const {
	return holds_reference() && AmplitudeService::get().banks().is_loaded(to_std(_loaded_file));
}

void AmplitudeSoundBank::set_bank(const Ref<AmplitudeSoundBankRef> &p_bank) {
	assign_ref_and_watch(this, _bank, p_bank);
}

PackedStringArray AmplitudeSoundBank::_get_configuration_warnings() const {
	PackedStringArray warnings;
	if (_bank.is_null()) {
		warnings.push_back("No bank is assigned: the node has nothing to load.");
	} else if (_bank->get_file().is_empty()) {
		warnings.push_back("The bank file name is empty.");
	} else if (_bank->get_file().begins_with("res://")) {
		warnings.push_back("The bank file must be a file name relative to the Amplitude build path (for example init.ambank), not a res:// path.");
	}
	return warnings;
}

Ref<AmplitudeSoundBankRef> AmplitudeSoundBank::get_bank() const {
	return _bank;
}

void AmplitudeSoundBank::set_load_on(LoadOn p_load_on) {
	_load_on = p_load_on;
}

AmplitudeSoundBank::LoadOn AmplitudeSoundBank::get_load_on() const {
	return _load_on;
}

void AmplitudeSoundBank::set_unload_on(UnloadOn p_unload_on) {
	_unload_on = p_unload_on;
}

AmplitudeSoundBank::UnloadOn AmplitudeSoundBank::get_unload_on() const {
	return _unload_on;
}

void AmplitudeSoundBank::_bind_methods() {
	BIND_ENUM_CONSTANT(LOAD_ON_NONE);
	BIND_ENUM_CONSTANT(LOAD_ON_ENTER_TREE);
	BIND_ENUM_CONSTANT(LOAD_ON_READY);
	BIND_ENUM_CONSTANT(UNLOAD_ON_NONE);
	BIND_ENUM_CONSTANT(UNLOAD_ON_EXIT_TREE);

	ClassDB::bind_method(D_METHOD("load"), &AmplitudeSoundBank::load);
	ClassDB::bind_method(D_METHOD("unload"), &AmplitudeSoundBank::unload);
	ClassDB::bind_method(D_METHOD("is_loaded"), &AmplitudeSoundBank::is_loaded);
	ClassDB::bind_method(D_METHOD("_get_configuration_warnings_for_tests"), &AmplitudeSoundBank::_get_configuration_warnings);
	ClassDB::bind_method(D_METHOD("_on_bank_loaded", "file"), &AmplitudeSoundBank::_on_bank_loaded);

	ClassDB::bind_method(D_METHOD("set_bank", "bank"), &AmplitudeSoundBank::set_bank);
	ClassDB::bind_method(D_METHOD("get_bank"), &AmplitudeSoundBank::get_bank);
	ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "bank", PROPERTY_HINT_RESOURCE_TYPE, "AmplitudeSoundBankRef"), "set_bank", "get_bank");

	ClassDB::bind_method(D_METHOD("set_load_on", "load_on"), &AmplitudeSoundBank::set_load_on);
	ClassDB::bind_method(D_METHOD("get_load_on"), &AmplitudeSoundBank::get_load_on);
	ADD_PROPERTY(PropertyInfo(Variant::INT, "load_on", PROPERTY_HINT_ENUM, "None,Enter Tree,Ready"), "set_load_on", "get_load_on");

	ClassDB::bind_method(D_METHOD("set_unload_on", "unload_on"), &AmplitudeSoundBank::set_unload_on);
	ClassDB::bind_method(D_METHOD("get_unload_on"), &AmplitudeSoundBank::get_unload_on);
	ADD_PROPERTY(PropertyInfo(Variant::INT, "unload_on", PROPERTY_HINT_ENUM, "None,Exit Tree"), "set_unload_on", "get_unload_on");

	ADD_SIGNAL(MethodInfo("loaded"));
	ADD_SIGNAL(MethodInfo("unloaded"));
}
