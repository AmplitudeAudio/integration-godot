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
#include "types/callback_state.h"

#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/core/binder_common.hpp>
#include <godot_cpp/variant/variant.hpp>
#include <godot_cpp/variant/vector2.hpp>
#include <godot_cpp/variant/vector3.hpp>

#include <SparkyStudios/Audio/Amplitude/Amplitude.h>

#include <cstdint>
#include <memory>

namespace godot {

/// Script handle to one playing sound. Becomes invalid when the sound ends or the engine stops.
/// Signals are emitted on the main thread; the natural end fires "ended" then "stopped", an
/// explicit stop fires only "stopped". When the engine stops under a still-playing channel, "stopped" fires once
/// (its sound is gone).
class AmplitudeChannel : public RefCounted, public amplitude_godot::AmplitudeService::Client {
	GDCLASS(AmplitudeChannel, RefCounted);

public:
	/// Mirrors the SDK's eChannelPlaybackState (same values).
	enum State {
		STOPPED = 0,
		PLAYING = 1,
		FADING_IN = 2,
		FADING_OUT = 3,
		SWITCHING_STATE = 4,
		PAUSED = 5,
		PENDING = 6,
	};

	/// Event codes carried from the SDK callbacks to the sink.
	enum EventCode {
		EVENT_BEGIN,
		EVENT_END,
		EVENT_STOP,
		EVENT_PAUSE,
		EVENT_RESUME,
		EVENT_LOOP,
	};

private:
	SparkyStudios::Audio::Amplitude::Channel _channel;
	uint64_t _session = 0;
	std::shared_ptr<amplitude_godot::CallbackState> _state;
	uint64_t _token = 0;
	/// Set when the SDK reports Stop (exactly once per play). Channel::Valid() stays true after that and
	/// the pooled slot may be reused, so the handle must not trust it.
	bool _ended = false;
	mutable bool _warned = false;

	/// True when the handle is usable; warns once per handle otherwise.
	bool check() const;

protected:
	static void _bind_methods();

public:
	AmplitudeChannel();
	~AmplitudeChannel() override;

	/// Wraps an SDK channel and registers its events. Returns null for an invalid channel.
	static Ref<AmplitudeChannel> wrap(const SparkyStudios::Audio::Amplitude::Channel &channel);

	/// `clock` is a frame of Amplitude.get_audio_clock(). A negative value means now.
	void stop(double fade = 0.0, int64_t clock = -1);
	void pause(double fade = 0.0, int64_t clock = -1);
	void resume(double fade = 0.0, int64_t clock = -1);
	/// Only works until the engine processes the play() that returned the channel. False when it is too late.
	bool schedule_start(int64_t clock);
	bool is_valid() const;
	State get_state() const;
	void set_gain(float gain);
	float get_gain() const;
	/// A Vector2 (mapped to Vector3(x, 0, y)) or a Vector3 in Godot space.
	void set_position(const Variant &position);
	/// Godot space, scene units. Zero once the channel has ended.
	Vector3 get_position() const;
	void set_playback_position(double seconds, int64_t clock = -1);
	/// Seconds. Zero once the channel has ended, and for a channel without a single position (several sounds at once,
	/// or separate instances).
	double get_playback_position() const;

	/// The wrapped SDK channel. Only use it while is_valid() is true.
	const SparkyStudios::Audio::Amplitude::Channel &sdk() const { return _channel; }

	// AmplitudeService::Client
	void on_engine_started() override {}
	void on_engine_stopping() override;

private:
	void on_event(int code);
};

} // namespace godot

VARIANT_ENUM_CAST(godot::AmplitudeChannel::State);
