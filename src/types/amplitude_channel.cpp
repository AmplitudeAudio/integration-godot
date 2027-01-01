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

#include "types/amplitude_channel.h"

#include "runtime/amplitude_service.h"
#include "runtime/coordinates_godot.h"
#include "runtime/sdk_time.h"

#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

namespace am = SparkyStudios::Audio::Amplitude;
using amplitude_godot::AmplitudeService;
using amplitude_godot::CallbackState;
using amplitude_godot::to_ms;
using amplitude_godot::to_seconds;

namespace godot {

namespace {
struct EventMapping {
	am::eChannelEvent sdk_event;
	AmplitudeChannel::EventCode code;
	const char *signal;
};

constexpr EventMapping kEvents[] = {
	{ am::eChannelEvent_Begin, AmplitudeChannel::EVENT_BEGIN, "began" },
	{ am::eChannelEvent_End, AmplitudeChannel::EVENT_END, "ended" },
	{ am::eChannelEvent_Stop, AmplitudeChannel::EVENT_STOP, "stopped" },
	{ am::eChannelEvent_Pause, AmplitudeChannel::EVENT_PAUSE, "paused" },
	{ am::eChannelEvent_Resume, AmplitudeChannel::EVENT_RESUME, "resumed" },
	{ am::eChannelEvent_Loop, AmplitudeChannel::EVENT_LOOP, "looped" },
};
} // namespace

void AmplitudeChannel::_bind_methods() {
	ClassDB::bind_method(D_METHOD("stop", "fade", "clock"), &AmplitudeChannel::stop, DEFVAL(0.0), DEFVAL(-1));
	ClassDB::bind_method(D_METHOD("pause", "fade", "clock"), &AmplitudeChannel::pause, DEFVAL(0.0), DEFVAL(-1));
	ClassDB::bind_method(D_METHOD("resume", "fade", "clock"), &AmplitudeChannel::resume, DEFVAL(0.0), DEFVAL(-1));
	ClassDB::bind_method(D_METHOD("schedule_start", "clock"), &AmplitudeChannel::schedule_start);
	ClassDB::bind_method(D_METHOD("is_valid"), &AmplitudeChannel::is_valid);
	ClassDB::bind_method(D_METHOD("get_state"), &AmplitudeChannel::get_state);
	ClassDB::bind_method(D_METHOD("set_gain", "gain"), &AmplitudeChannel::set_gain);
	ClassDB::bind_method(D_METHOD("get_gain"), &AmplitudeChannel::get_gain);
	ClassDB::bind_method(D_METHOD("set_position", "position"), &AmplitudeChannel::set_position);
	ClassDB::bind_method(D_METHOD("get_position"), &AmplitudeChannel::get_position);
	ClassDB::bind_method(D_METHOD("set_playback_position", "seconds", "clock"), &AmplitudeChannel::set_playback_position, DEFVAL(-1));
	ClassDB::bind_method(D_METHOD("get_playback_position"), &AmplitudeChannel::get_playback_position);

	BIND_ENUM_CONSTANT(STOPPED);
	BIND_ENUM_CONSTANT(PLAYING);
	BIND_ENUM_CONSTANT(FADING_IN);
	BIND_ENUM_CONSTANT(FADING_OUT);
	BIND_ENUM_CONSTANT(SWITCHING_STATE);
	BIND_ENUM_CONSTANT(PAUSED);
	BIND_ENUM_CONSTANT(PENDING);

	for (const EventMapping &event : kEvents) {
		ADD_SIGNAL(MethodInfo(event.signal));
	}
}

AmplitudeChannel::AmplitudeChannel() {
	// The SDK channel dies with the engine and its Stop callback never arrives: on_engine_stopping() reports it.
	AmplitudeService::get().register_client(this);
}

AmplitudeChannel::~AmplitudeChannel() {
	AmplitudeService::get().unregister_client(this);
	if (_state != nullptr) {
		_state->detach();
		AmplitudeService::get().callbacks().remove(_token);
	}
}

Ref<AmplitudeChannel> AmplitudeChannel::wrap(const am::Channel &channel) {
	AmplitudeService &service = AmplitudeService::get();
	if (!service.is_running() || !channel.Valid()) {
		return Ref<AmplitudeChannel>();
	}
	Ref<AmplitudeChannel> handle;
	handle.instantiate();
	handle->_channel = channel;
	handle->_session = service.session();
	handle->_state = std::make_shared<CallbackState>(handle->_session);
	handle->_token = service.callbacks().add(handle->_state);
	AmplitudeChannel *raw = handle.ptr();
	handle->_state->attach([raw](int code) { raw->on_event(code); });

	// The SDK cannot unregister callbacks: they only carry the token, never a pointer.
	const uint64_t token = handle->_token;
	for (const EventMapping &event : kEvents) {
		const int code = static_cast<int>(event.code);
		channel.On(event.sdk_event, [token, code](am::ChannelEventInfo) {
			AmplitudeService::get().post_callback(token, code);
		});
	}
	return handle;
}

void AmplitudeChannel::on_event(int code) {
	// A handler may drop the last reference while the signal is being emitted.
	const Ref<AmplitudeChannel> self(this);
	if (code == EVENT_STOP) {
		_ended = true;
	}
	for (const EventMapping &event : kEvents) {
		if (static_cast<int>(event.code) == code) {
			emit_signal(event.signal);
			return;
		}
	}
}

void AmplitudeChannel::on_engine_stopping() {
	if (_ended || _state == nullptr) {
		return;
	}
	// Registered after the emitter that owns it, so it is notified first (reverse order): the emitter forwards
	// this single "stopped" and does not emit its own.
	const Ref<AmplitudeChannel> self(this);
	_ended = true;
	emit_signal("stopped");
}

bool AmplitudeChannel::is_valid() const {
	const AmplitudeService &service = AmplitudeService::get();
	return !_ended && service.is_running() && _session == service.session() && _channel.Valid();
}

bool AmplitudeChannel::check() const {
	if (is_valid()) {
		return true;
	}
	if (!_warned) {
		_warned = true;
		UtilityFunctions::push_warning("[Amplitude] AmplitudeChannel used after it ended or the engine stopped (the channel is no longer valid)");
	}
	return false;
}

void AmplitudeChannel::stop(double fade, int64_t clock) {
	if (!check()) {
		return;
	}
	if (clock < 0) {
		_channel.Stop(to_ms(fade));
	} else {
		_channel.Stop(to_ms(fade), static_cast<am::AmUInt64>(clock));
	}
}

void AmplitudeChannel::pause(double fade, int64_t clock) {
	if (!check()) {
		return;
	}
	if (clock < 0) {
		_channel.Pause(to_ms(fade));
	} else {
		_channel.Pause(to_ms(fade), static_cast<am::AmUInt64>(clock));
	}
}

void AmplitudeChannel::resume(double fade, int64_t clock) {
	if (!check()) {
		return;
	}
	if (clock < 0) {
		_channel.Resume(to_ms(fade));
	} else {
		_channel.Resume(to_ms(fade), static_cast<am::AmUInt64>(clock));
	}
}

bool AmplitudeChannel::schedule_start(int64_t clock) {
	// A frame in the past starts the sound as soon as possible, so a negative one does too.
	return check() && _channel.ScheduleStart(static_cast<am::AmUInt64>(clock < 0 ? 0 : clock));
}

AmplitudeChannel::State AmplitudeChannel::get_state() const {
	// A pure query: quiet on an ended channel (only mutators warn).
	if (!is_valid()) {
		return STOPPED;
	}
	return static_cast<State>(static_cast<int>(_channel.GetPlaybackState()));
}

void AmplitudeChannel::set_gain(float gain) {
	if (check()) {
		_channel.SetGain(gain);
	}
}

float AmplitudeChannel::get_gain() const {
	return is_valid() ? _channel.GetGain() : 0.0f;
}

void AmplitudeChannel::set_position(const Variant &position) {
	Vector3 point;
	switch (position.get_type()) {
		case Variant::VECTOR2: {
			// 2D maps Vector2(x, y) to Vector3(x, depth, y) with depth 0.
			const Vector2 p = position;
			point = Vector3(p.x, 0.0f, p.y);
		} break;
		case Variant::VECTOR3:
			point = position;
			break;
		default:
			UtilityFunctions::push_error(String("[Amplitude] AmplitudeChannel.set_position() expects a Vector2 or a Vector3, got: ") + Variant::get_type_name(position.get_type()));
			return;
	}
	if (check()) {
		_channel.SetLocation(amplitude_godot::to_am_position(point, AmplitudeService::get().config().units_per_meter));
	}
}

Vector3 AmplitudeChannel::get_position() const {
	return is_valid() ? amplitude_godot::to_godot_position(_channel.GetLocation(), AmplitudeService::get().config().units_per_meter) : Vector3();
}

void AmplitudeChannel::set_playback_position(double seconds, int64_t clock) {
	if (!check()) {
		return;
	}
	const bool accepted = clock < 0 ? _channel.SetPlaybackPosition(to_ms(seconds)) : _channel.SetPlaybackPosition(to_ms(seconds), static_cast<am::AmUInt64>(clock));
	if (!accepted) {
		UtilityFunctions::push_warning("[Amplitude] AmplitudeChannel.set_playback_position() was rejected by the engine");
	}
}

double AmplitudeChannel::get_playback_position() const {
	return is_valid() ? to_seconds(_channel.GetPlaybackPosition()) : 0.0;
}

} // namespace godot
