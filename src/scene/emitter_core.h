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

#include "scene/entity_core.h"
#include "types/amplitude_channel.h"
#include "types/amplitude_refs.h"

#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/variant/array.hpp>
#include <godot_cpp/variant/callable.hpp>
#include <godot_cpp/variant/vector3.hpp>

#include <array>
#include <cstdint>
#include <vector>

namespace godot {

enum class EmitterSpatialization : int {
	Auto,
	Entity,
	Position,
	None,
};

/// Mirrors the SDK's eChannelInstanceMode, plus None (no instancing).
enum class EmitterInstanceMode : int {
	None,
	Blended,
	Separate,
};

/// Values of the emitter node properties that influence a play.
struct EmitterSettings {
	Ref<AmplitudeSoundObjectRef> sound;
	float gain = 1.0f;
	EmitterSpatialization spatialization = EmitterSpatialization::Auto;
	EmitterInstanceMode instance_mode = EmitterInstanceMode::None;
	/// The emitter's `instances` property: NodePaths relative to the owner.
	Array instance_paths;
	/// Height of the 2D plane the instances share with the emitter (2D emitters only).
	float depth = 0.0f;
};

/// The play logic shared by AmplitudeEmitter2D and AmplitudeEmitter3D. Not a Godot class. Main thread only.
/// The owner must bind a method named "_on_channel_event" taking one int (an AmplitudeChannel::EventCode);
/// the core connects the current channel's signals to it and re-emits them on the owner as
/// started / finished / stopped / paused / resumed / looped.
/// The ancestor AmplitudeEntity is re-resolved at every play: the core never keeps it.
class EmitterCore {
public:
	explicit EmitterCore(Node *owner);
	~EmitterCore();
	EmitterCore(const EmitterCore &) = delete;
	EmitterCore &operator=(const EmitterCore &) = delete;

	/// The private entity (used only when there is no ancestor entity).
	EntityCore &entity() { return _entity; }

	/// Creates the private entity when the spatialization needs one and there is no ancestor entity.
	/// Called by play() only: an idle emitter holds no entity. The entity is released when the channel
	/// delivers Stop. After a failed attempt (pool exhausted, error already logged) it is not retried until the
	/// node leaves the tree or the engine stops.
	void ensure_private_entity(EmitterSpatialization spatialization);

	/// Plays the sound; position is the node position in Godot space (used by Position mode).
	/// Stops the previous channel without a fade first. Returns false when nothing was started.
	bool play(const EmitterSettings &settings, const Vector3 &position);
	void stop(double fade_seconds);
	void pause(double fade_seconds);
	void resume(double fade_seconds);
	bool is_playing() const;
	/// Playing or paused with no stop requested (a fading-out channel is not): a sound worth restarting.
	bool is_restartable() const;
	/// The current channel, or null when idle.
	Ref<AmplitudeChannel> get_channel() const;
	void set_gain(float gain);
	/// Position mode, attached: moves the channel to position (Godot space).
	void follow(const Vector3 &position);

	/// The node whose entity the next play would use (the ancestor entity node, the owner for its private
	/// entity), or nullptr.
	Node *entity_owner(EmitterSpatialization spatialization) const;
	/// The spatial state of the entity this emitter resolves (ancestor entity, else its private one).
	Dictionary spatial_state() const;

	/// The owner leaves the tree. stop = true stops the channel (with fade) and keeps listening to it;
	/// otherwise the channel is detached and keeps playing. A channel bound to the private entity is moved
	/// to position before the entity is released.
	void exit_tree(bool stop, double fade_seconds, const Vector3 &position);

	/// The engine is stopping: drops the channel and the private entity, and emits "stopped" once when a
	/// channel was playing. Returns true in that case.
	bool engine_stopping();

	/// Forwards a channel event as an owner signal.
	void on_event(int code);

	/// Adds a sound instance node to the instance set (a node that is not a sound instance is an error). It binds at
	/// the next reconcile.
	void add_instance(Node *node);
	/// Removes it from the runtime set (it stays in the set when it is also a child or listed in `instances`). It is
	/// unbound at the next reconcile.
	void remove_instance(Node *node);
	/// Binds every eligible instance of the set that is not bound and unbinds the ones that are freed, out of the set,
	/// hidden or taken over. Does nothing unless the current channel was started with instancing.
	void reconcile(const EmitterSettings &settings);
	/// Instances bound to the current channel.
	int bound_instance_count() const { return static_cast<int>(_bound.size()); }

private:
	/// One SDK instance of the current channel. The node is looked up by object id: it may be freed at any time.
	struct BoundInstance {
		uint64_t object_id = 0;
		int64_t instance_id = 0;
	};

	/// remove_from_channel = false once the channel stopped, ended or the engine is stopping.
	void unbind_all(bool remove_from_channel);
	void collect_candidates(const EmitterSettings &settings, std::vector<Node *> &out);
	bool channel_accepts_instances() const;

	void connect_channel();
	void disconnect_channel();

	Node *_owner;
	EntityCore _entity;
	Ref<AmplitudeChannel> _channel;
	std::array<Callable, 6> _handlers;
	bool _connected = false;
	bool _on_private_entity = false;
	/// A channel was started and its Stop has not been delivered yet. Unlike the channel handle it survives
	/// the engine stopping (the handle is invalid by then).
	bool _active = false;
	/// The channel reported its Stop while the engine was stopping (see on_event / engine_stopping).
	bool _stop_reported_by_engine = false;
	bool _private_failed = false;
	/// The current channel has instancing enabled (play() did it, in the mode the settings asked for).
	bool _instancing = false;
	bool _separate = false;
	bool _cap_warned = false;
	/// stop() was called on the current channel (cleared by play()).
	bool _stop_requested = false;
	std::vector<BoundInstance> _bound;
	/// Objects added with add_instance().
	std::vector<uint64_t> _extra_instances;
};

/// The nearest AmplitudeEntity2D/3D ancestor node of from, or nullptr.
Node *find_ancestor_entity_node(const Node *from);

} // namespace godot
