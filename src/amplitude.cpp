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
#include "scene/listener_core.h"
#include "types/amplitude_refs.h"
#include "types/amplitude_channel.h"

#include <godot_cpp/classes/engine.hpp>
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

	// TEMPORARY (removed in Task 9)
	ClassDB::bind_method(D_METHOD("_test_play", "id"), &Amplitude::_test_play);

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

// TEMPORARY (removed in Task 9)
Ref<AmplitudeChannel> Amplitude::_test_play(int64_t p_id) {
	if (!require_running("_test_play")) {
		return Ref<AmplitudeChannel>();
	}
	AmplitudeService &service = AmplitudeService::get();
	return AmplitudeChannel::wrap(amEngine->Play(static_cast<SparkyStudios::Audio::Amplitude::AmObjectID>(p_id), service.global_entity()));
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
