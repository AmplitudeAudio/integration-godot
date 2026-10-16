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

#include "scene/amplitude_bank.h"

#include "runtime/amplitude_service.h"

#include <godot_cpp/classes/engine.hpp>

using namespace godot;
using amplitude_godot::AmplitudeService;

void AmplitudeBank::_enter_tree() {
	if (Engine::get_singleton()->is_editor_hint() || _registered) {
		return;
	}
	_registered = true;
	AmplitudeService::get().register_client(this);
}

void AmplitudeBank::on_engine_started() {
	// A restart: the registry dropped every bank, so reload this node's bank.
	if (_load_on_ready && is_inside_tree() && is_node_ready()) {
		load_bank();
	}
}

void AmplitudeBank::on_engine_stopping() {
	// The registry drops every reference on shutdown; this node no longer owns one.
	_bank_loaded = false;
}

void AmplitudeBank::_ready() {
	if (Engine::get_singleton()->is_editor_hint()) {
		return;
	}
	if (_load_on_ready) {
		load_bank();
	}
}

void AmplitudeBank::_exit_tree() {
	if (_registered) {
		_registered = false;
		AmplitudeService::get().unregister_client(this);
	}
	unload_bank();
}

void AmplitudeBank::load_bank() {
	if (Engine::get_singleton()->is_editor_hint() || !AmplitudeService::get().is_running()) {
		return;
	}
	if (_bank_loaded) {
		unload_bank();
	}
	if (_bank_path.is_empty()) {
		return;
	}
	if (AmplitudeService::get().load_bank(_bank_path.utf8().get_data()) == OK) {
		_bank_loaded = true;
		_loaded_path = _bank_path;
	}
}

void AmplitudeBank::unload_bank() {
	if (!_bank_loaded) {
		return;
	}
	_bank_loaded = false;
	// After engine shutdown the registry already dropped every bank.
	if (AmplitudeService::get().is_running()) {
		AmplitudeService::get().unload_bank(_loaded_path.utf8().get_data());
	}
}

void AmplitudeBank::set_bank_path(const String &path) {
	_bank_path = path;
}

String AmplitudeBank::get_bank_path() const {
	return _bank_path;
}

void AmplitudeBank::set_load_on_ready(bool load_on_ready) {
	_load_on_ready = load_on_ready;
}

bool AmplitudeBank::is_load_on_ready() const {
	return _load_on_ready;
}

void AmplitudeBank::_bind_methods() {
	ClassDB::bind_method(D_METHOD("load_bank"), &AmplitudeBank::load_bank);
	ClassDB::bind_method(D_METHOD("unload_bank"), &AmplitudeBank::unload_bank);
	ClassDB::bind_method(D_METHOD("set_bank_path", "path"), &AmplitudeBank::set_bank_path);
	ClassDB::bind_method(D_METHOD("get_bank_path"), &AmplitudeBank::get_bank_path);
	ClassDB::bind_method(D_METHOD("set_load_on_ready", "load_on_ready"), &AmplitudeBank::set_load_on_ready);
	ClassDB::bind_method(D_METHOD("is_load_on_ready"), &AmplitudeBank::is_load_on_ready);

	ADD_PROPERTY(PropertyInfo(Variant::STRING, "bank_path", PROPERTY_HINT_FILE, "Amplitude Sound Bank (*.ambank)"), "set_bank_path", "get_bank_path");
	ADD_PROPERTY(PropertyInfo(Variant::BOOL, "load_on_ready", PROPERTY_HINT_NONE), "set_load_on_ready", "is_load_on_ready");
}
