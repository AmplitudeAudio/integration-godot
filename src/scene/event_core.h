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
#include "scene/pending_triggers.h"
#include "types/amplitude_event_handle.h"
#include "types/amplitude_refs.h"

#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/classes/ref.hpp>

#include <vector>

namespace godot {

/// The trigger logic shared by AmplitudeEvent2D and AmplitudeEvent3D. Not a Godot class. Main thread only.
/// The owner must bind a method named "_on_handle_finished" taking (bool aborted, int handle_instance_id); the
/// core connects each handle's "finished" signal to it and re-emits it on the owner as finished(handle, aborted).
/// The core also emits "triggered(handle)" on the owner. The ancestor AmplitudeEntity is re-resolved at every
/// trigger: the core never keeps it.
class EventCore {
public:
	explicit EventCore(Node *owner);
	~EventCore() = default;
	EventCore(const EventCore &) = delete;
	EventCore &operator=(const EventCore &) = delete;

	/// The private entity (used only when there is no ancestor entity).
	EntityCore &entity() { return _entity; }

	/// Creates the private entity when there is no ancestor entity. Called before a trigger only: an idle
	/// event node holds no entity. After a failed attempt (pool exhausted, error already logged) it is not
	/// retried until the node leaves the tree or the engine stops, and events run on the global entity.
	void ensure_private_entity();
	/// Releases the private entity when no triggered event is running anymore.
	void release_idle_entity();

	/// Triggers now (engine running). Null when nothing was started (the error or warning is logged).
	Ref<AmplitudeEventHandle> trigger_now(const Ref<AmplitudeEventRef> &event);
	/// Accepts a trigger for later: a pending handle bound by fire_pending().
	Ref<AmplitudeEventHandle> defer();
	/// The pending triggers have to be fired.
	bool has_pending() const { return _pending.size() > 0; }
	/// Fires every pending trigger (engine running). Emits "triggered" for each one that started.
	void fire_pending(const Ref<AmplitudeEventRef> &event);

	void cancel_all();
	bool is_running() const;

	/// The owner leaves the tree. Pending triggers are cancelled. Running events are cancelled when cancel is
	/// true or when they run on the private entity (an SDK event instance cannot outlive the entity it was
	/// started on); otherwise they are detached and keep running. The private entity is released.
	void exit_tree(bool cancel);

	/// The engine is stopping: emits finished(handle, true) once for each running event, drops them all and
	/// releases the private entity. Pending triggers stay queued.
	void engine_stopping();

	/// The node whose entity the events use (the ancestor entity node, the owner for its private entity), or nullptr.
	Node *entity_owner() const;
	/// The spatial state of the entity this event resolves (ancestor entity, else its private one).
	Dictionary spatial_state() const;

	/// A handle reported its end.
	void on_handle_finished(bool aborted, int64_t handle_id);

private:
	Callable finished_callable(const Ref<AmplitudeEventHandle> &handle) const;
	void connect_handle(const Ref<AmplitudeEventHandle> &handle);
	void disconnect_handle(const Ref<AmplitudeEventHandle> &handle);
	/// Starts the event on the right entity. An invalid canceler when nothing started (logged).
	SparkyStudios::Audio::Amplitude::EventCanceler start(const Ref<AmplitudeEventRef> &event);

	Node *_owner;
	EntityCore _entity;
	/// Every handle this node triggered that has not reported its end: bound ones and pending ones.
	std::vector<Ref<AmplitudeEventHandle>> _handles;
	amplitude_godot::PendingTriggers<Ref<AmplitudeEventHandle>> _pending;
	bool _private_failed = false;
};

} // namespace godot
