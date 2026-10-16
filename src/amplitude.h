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

#include "runtime/amplitude_service.h"

#include <godot_cpp/classes/object.hpp>
#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/variant.hpp>

#include <set>
#include <string>

namespace godot {

class AmplitudeChannel;

/// The `Amplitude` engine singleton: GDScript-facing facade of AmplitudeService.
class Amplitude : public Object, public amplitude_godot::AmplitudeService::Client {
	GDCLASS(Amplitude, Object);

public:
	static Amplitude *get_singleton();

	Amplitude();
	~Amplitude() override;

	bool is_running() const;
	Error start();
	void stop();

	/// Each bank argument is an AmplitudeSoundBankRef or a bank file name (String).
	Error load_bank(const Variant &p_bank);
	void unload_bank(const Variant &p_bank);
	bool is_bank_loaded(const Variant &p_bank) const;

	void set_master_gain(float p_gain);
	float get_master_gain() const;
	void set_mute(bool p_mute);
	bool is_muted() const;
	void pause(bool p_pause);
	bool is_paused() const;
	void stop_all();

	/// True when at least one AmplitudeListener node is in the scene while the engine runs.
	bool has_listener() const;

	String get_file_system_kind() const;

	// TEMPORARY (removed in Task 9): plays a sound by id on the global entity.
	Ref<AmplitudeChannel> _test_play(int64_t p_id);

	// AmplitudeService::Client
	void on_engine_started() override;
	void on_engine_stopping() override;

protected:
	static void _bind_methods();

private:
	/// Returns true when the engine runs; otherwise warns once per method name.
	bool require_running(const char *p_method) const;
	void _warn_if_no_runtime();

	static Amplitude *singleton;
	mutable std::set<std::string> _warned;
	bool _warned_no_runtime = false;
};

} // namespace godot
