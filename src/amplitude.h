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
#include <godot_cpp/core/binder_common.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/variant.hpp>

#include <SparkyStudios/Audio/Amplitude/Amplitude.h>

#include <set>
#include <string>

namespace godot {

class AmplitudeChannel;
class AmplitudeEventHandle;
class Node;

/// The `Amplitude` engine singleton: GDScript-facing facade of AmplitudeService.
class Amplitude : public Object, public amplitude_godot::AmplitudeService::Client {
	GDCLASS(Amplitude, Object);

public:
	/// Mirrors the SDK's eDeviceNotification (same values).
	enum DeviceNotification {
		DEVICE_OPENED = SparkyStudios::Audio::Amplitude::eDeviceNotification_Opened,
		DEVICE_STARTED = SparkyStudios::Audio::Amplitude::eDeviceNotification_Started,
		DEVICE_REROUTED = SparkyStudios::Audio::Amplitude::eDeviceNotification_Rerouted,
		DEVICE_STOPPED = SparkyStudios::Audio::Amplitude::eDeviceNotification_Stopped,
		DEVICE_CLOSED = SparkyStudios::Audio::Amplitude::eDeviceNotification_Closed,
	};

	static Amplitude *get_singleton();

	Amplitude();
	~Amplitude() override;

	bool is_running() const;
	/// {rays_last_tick, targets_updated_last_tick, targets, sources, rooms, environments}.
	Dictionary get_spatial_stats_for_tests() const;
	Array get_orphan_spatial_states_for_tests() const;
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
	/// The mixer's clock, in frames since the engine started. It holds while the engine is paused.
	int64_t get_audio_clock() const;
	/// Frames per second of the audio clock.
	int64_t get_audio_clock_rate() const;

	/// True when at least one AmplitudeListener node is in the scene while the engine runs.
	bool has_listener() const;

	/// "version" ("1.0.0") and "build" of the SDK. Works while the engine is stopped.
	Dictionary get_sdk_info() const;
	/// "name", "driver", "sample_rate" and "channels" of the output. Quiet, and empty, while the engine is stopped.
	Dictionary get_output_device() const;

	String get_file_system_kind() const;
	/// True when the SDK plugin with that name (from its descriptor) is registered. Quiet, and false, while stopped.
	bool is_plugin_registered(const String &p_name) const;

	// Playback. Every reference parameter is a reference resource, a String name or an int id.
	/// p_position: null (global entity), Vector2 (depth 0) or Vector3.
	Ref<AmplitudeChannel> play(const Variant &p_sound, const Variant &p_position = Variant(), float p_gain = 1.0f);
	Ref<AmplitudeChannel> play_on(const Variant &p_sound, Node *p_node, float p_gain = 1.0f);

	// Events
	Ref<AmplitudeEventHandle> trigger_event(const Variant &p_event, Node *p_node = nullptr);
	void cancel_events(Node *p_node);
	void cancel_all_events();

	// RTPC, switches, buses
	void set_rtpc(const Variant &p_rtpc, float p_value);
	float get_rtpc(const Variant &p_rtpc) const;
	void reset_rtpc(const Variant &p_rtpc);
	float get_rtpc_min(const Variant &p_rtpc) const;
	float get_rtpc_max(const Variant &p_rtpc) const;
	float get_rtpc_default(const Variant &p_rtpc) const;
	void set_switch_state(const Variant &p_switch, const Variant &p_state);
	int64_t get_switch_state(const Variant &p_switch) const;
	void set_bus_gain(const Variant &p_bus, float p_gain);
	float get_bus_gain(const Variant &p_bus) const;
	/// The gain the bus plays at: its own gain, fades and ducking, times the final gain of its parent.
	float get_bus_final_gain(const Variant &p_bus) const;
	void fade_bus(const Variant &p_bus, float p_gain, double p_seconds);
	void set_bus_mute(const Variant &p_bus, bool p_mute);
	bool is_bus_muted(const Variant &p_bus) const;

	// AmplitudeService::Client
	void on_engine_started() override;
	void on_engine_stopping() override;

protected:
	static void _bind_methods();

private:
	/// Returns true when the engine runs; otherwise warns once per method name.
	bool require_running(const char *p_method) const;
	/// Wraps a started channel and ties the release of its hidden entity (p_lease, 0 = none) to the SDK Stop callback.
	Ref<AmplitudeChannel> finish_play(const SparkyStudios::Audio::Amplitude::Channel &p_channel, uint64_t p_lease, const char *p_method);
	void _warn_if_no_runtime();

	static Amplitude *singleton;
	mutable std::set<std::string> _warned;
	bool _warned_no_runtime = false;
};

} // namespace godot

VARIANT_ENUM_CAST(godot::Amplitude::DeviceNotification);
