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

#include "scene/emitter_core.h"

#include "runtime/amplitude_service.h"
#include "runtime/coordinates_godot.h"
#include "runtime/node_entity_registry.h"
#include "scene/amplitude_entity_node.h"
#include "scene/listener_core.h"

#include <godot_cpp/variant/array.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

using namespace SparkyStudios::Audio::Amplitude;
using amplitude_godot::AmplitudeService;

// godot::Engine would otherwise shadow the SDK engine type.
using AmEngine = SparkyStudios::Audio::Amplitude::Engine;

namespace godot {

namespace {
struct SignalMapping {
	const char *channel_signal;
	const char *emitter_signal;
};

// Indexed by AmplitudeChannel::EventCode.
constexpr SignalMapping kSignals[] = {
	{ "began", "started" },
	{ "ended", "finished" },
	{ "stopped", "stopped" },
	{ "paused", "paused" },
	{ "resumed", "resumed" },
	{ "looped", "looped" },
};
constexpr int kSignalCount = sizeof(kSignals) / sizeof(kSignals[0]);

bool needs_entity(EmitterSpatialization spatialization) {
	return spatialization == EmitterSpatialization::Auto || spatialization == EmitterSpatialization::Entity;
}
} // namespace

Node *find_ancestor_entity_node(const Node *from) {
	if (from == nullptr) {
		return nullptr;
	}
	for (Node *node = from->get_parent(); node != nullptr; node = node->get_parent()) {
		if (Object::cast_to<AmplitudeEntity3D>(node) != nullptr || Object::cast_to<AmplitudeEntity2D>(node) != nullptr) {
			return node;
		}
	}
	return nullptr;
}

EmitterCore::EmitterCore(Node *owner) :
		_owner(owner), _entity(owner) {
	static_assert(std::tuple_size<decltype(_handlers)>::value == kSignalCount, "one handler per channel signal");
	for (int i = 0; i < kSignalCount; ++i) {
		_handlers[i] = Callable(owner, "_on_channel_event").bind(i);
	}
}

void EmitterCore::ensure_private_entity(EmitterSpatialization spatialization) {
	if (_private_failed || _entity.valid() || !needs_entity(spatialization) || !AmplitudeService::get().is_running()) {
		return;
	}
	if (find_ancestor_entity(_owner) != nullptr) {
		return;
	}
	_entity.create(static_cast<uint64_t>(_owner->get_instance_id()));
	_private_failed = !_entity.valid();
}

void EmitterCore::connect_channel() {
	if (_channel.is_null() || _connected) {
		return;
	}
	for (int i = 0; i < kSignalCount; ++i) {
		_channel->connect(kSignals[i].channel_signal, _handlers[i]);
	}
	_connected = true;
}

void EmitterCore::disconnect_channel() {
	if (_channel.is_valid() && _connected) {
		for (int i = 0; i < kSignalCount; ++i) {
			if (_channel->is_connected(kSignals[i].channel_signal, _handlers[i])) {
				_channel->disconnect(kSignals[i].channel_signal, _handlers[i]);
			}
		}
	}
	_connected = false;
}

bool EmitterCore::play(const EmitterSettings &settings, const Vector3 &position) {
	ListenerCore::warn_if_none();

	// Restart: the old channel is silenced first and must not report back.
	if (_channel.is_valid()) {
		disconnect_channel();
		if (_channel->is_valid()) {
			_channel->stop(0.0);
		}
		_channel.unref();
	}
	_on_private_entity = false;
	_active = false;
	_stop_reported_by_engine = false;

	if (settings.sound.is_null()) {
		UtilityFunctions::push_error("[Amplitude] AmplitudeEmitter: no sound is assigned");
		return false;
	}
	const AmObjectID id = amplitude_refs::resolve_sound_object(*settings.sound.ptr());
	if (id == kAmInvalidObjectId || amEngine == nullptr) {
		return false;
	}

	ensure_private_entity(settings.spatialization);

	Channel channel;
	bool spatial = false;
	if (needs_entity(settings.spatialization)) {
		EntityCore *ancestor = find_ancestor_entity(_owner);
		EntityCore *target = ancestor != nullptr ? ancestor : &_entity;
		if (target->valid()) {
			channel = amEngine->Play(id, target->sdk(), settings.gain);
			spatial = true;
			_on_private_entity = target == &_entity;
		}
	} else if (settings.spatialization == EmitterSpatialization::Position) {
		channel = amEngine->Play(id, amplitude_godot::to_am_position(position, AmplitudeService::get().config().units_per_meter), settings.gain);
		spatial = true;
	}
	if (!spatial) {
		channel = amEngine->Play(id);
		if (channel.Valid()) {
			channel.SetGain(settings.gain);
		}
	}

	_channel = AmplitudeChannel::wrap(channel);
	if (_channel.is_null()) {
		UtilityFunctions::push_warning(String("[Amplitude] AmplitudeEmitter: the engine did not start the sound '{0}' (id {1})").format(Array::make(settings.sound->get_name(), settings.sound->get_id())));
		_on_private_entity = false;
		return false;
	}
	connect_channel();
	_active = true;
	return true;
}

void EmitterCore::stop(double fade_seconds) {
	if (_channel.is_valid() && _channel->is_valid()) {
		_channel->stop(fade_seconds);
	}
}

void EmitterCore::pause(double fade_seconds) {
	if (_channel.is_valid() && _channel->is_valid()) {
		_channel->pause(fade_seconds);
	}
}

void EmitterCore::resume(double fade_seconds) {
	if (_channel.is_valid() && _channel->is_valid()) {
		_channel->resume(fade_seconds);
	}
}

bool EmitterCore::is_playing() const {
	return _channel.is_valid() && _channel->is_valid() && _channel->get_state() != AmplitudeChannel::STOPPED;
}

Ref<AmplitudeChannel> EmitterCore::get_channel() const {
	if (_channel.is_valid() && _channel->is_valid()) {
		return _channel;
	}
	return Ref<AmplitudeChannel>();
}

void EmitterCore::set_gain(float gain) {
	if (_channel.is_valid() && _channel->is_valid()) {
		_channel->set_gain(gain);
	}
}

void EmitterCore::follow(const Vector3 &position) {
	if (_channel.is_valid() && _channel->is_valid()) {
		_channel->set_position(position);
	}
}

Node *EmitterCore::entity_owner(EmitterSpatialization spatialization) const {
	if (!needs_entity(spatialization)) {
		return nullptr;
	}
	if (Node *ancestor = find_ancestor_entity_node(_owner)) {
		return ancestor;
	}
	return _entity.valid() ? _owner : nullptr;
}

Dictionary EmitterCore::spatial_state() const {
	if (EntityCore *ancestor = find_ancestor_entity(_owner)) {
		return ancestor->spatial_state();
	}
	return _entity.spatial_state();
}

void EmitterCore::exit_tree(bool stop, double fade_seconds, const Vector3 &position) {
	if (stop) {
		this->stop(fade_seconds);
	} else {
		disconnect_channel();
	}
	// A channel bound to the private entity would lose its location when the entity goes away. The SDK ignores
	// Channel::SetLocation while the entity is alive, so the channel is re-pointed after the release.
	// Voices still playing on the private entity keep it (orphan record, frozen at its last transform).
	const bool handed_off = AmplitudeService::get().node_entities().hand_off(_entity, false);
	const bool repoint = !handed_off && _on_private_entity && _channel.is_valid() && _channel->is_valid();
	_private_failed = false;
	if (repoint) {
		_channel->set_position(position);
	}
	if (!stop) {
		_channel.unref();
		_active = false;
	}
	_on_private_entity = false;
}

bool EmitterCore::engine_stopping() {
	const bool was_playing = _active;
	// The channel already reported its stop while the engine was stopping (it is notified first): do not repeat it.
	const bool stop_reported = _stop_reported_by_engine;
	_stop_reported_by_engine = false;
	_active = false;
	disconnect_channel();
	_channel.unref();
	_on_private_entity = false;
	_entity.release();
	_private_failed = false;
	if (was_playing && !stop_reported) {
		_owner->emit_signal("stopped");
	}
	return was_playing;
}

void EmitterCore::on_event(int code) {
	if (code == AmplitudeChannel::EVENT_STOP && AmplitudeService::get().is_shutting_down()) {
		// The engine stops under the channel: engine_stopping() follows and still needs to know the emitter was
		// playing (it plays again after a restart), so _active is left alone.
		_stop_reported_by_engine = true;
		_owner->emit_signal("stopped");
		return;
	}
	if (code == AmplitudeChannel::EVENT_STOP) {
		_active = false;
	}
	if (code == AmplitudeChannel::EVENT_STOP && _on_private_entity) {
		// The channel is done: the pool slot goes back before handlers run (a handler may play again).
		_entity.release();
		_on_private_entity = false;
	}
	if (code >= 0 && code < kSignalCount) {
		_owner->emit_signal(kSignals[code].emitter_signal);
	}
}

} // namespace godot
