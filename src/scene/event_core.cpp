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

#include "scene/event_core.h"

#include "runtime/amplitude_service.h"
#include "runtime/node_entity_registry.h"
#include "scene/emitter_core.h"
#include "scene/listener_core.h"

#include <godot_cpp/core/object.hpp>
#include <algorithm>
#include <godot_cpp/variant/utility_functions.hpp>

using namespace SparkyStudios::Audio::Amplitude;
using amplitude_godot::AmplitudeService;
using amplitude_godot::Playable;

// godot::Engine would otherwise shadow the SDK engine type.
using AmEngine = SparkyStudios::Audio::Amplitude::Engine;

namespace godot {

namespace {
bool owner_alive(uint64_t id) {
	return ObjectDB::get_instance(id) != nullptr;
}
} // namespace

EventCore::EventCore(Node *owner) :
		_owner(owner), _entity(owner) {}

Callable EventCore::finished_callable(const Ref<AmplitudeEventHandle> &handle) const {
	return Callable(_owner, "_on_handle_finished").bind(static_cast<int64_t>(handle->get_instance_id()));
}

void EventCore::connect_handle(const Ref<AmplitudeEventHandle> &handle) {
	handle->connect("finished", finished_callable(handle));
	_handles.push_back(handle);
}

void EventCore::disconnect_handle(const Ref<AmplitudeEventHandle> &handle) {
	const Callable callable = finished_callable(handle);
	if (handle->is_connected("finished", callable)) {
		handle->disconnect("finished", callable);
	}
}

void EventCore::ensure_private_entity() {
	if (_private_failed || _entity.valid() || !AmplitudeService::get().is_running()) {
		return;
	}
	if (find_ancestor_entity(_owner) != nullptr) {
		return;
	}
	_entity.create(static_cast<uint64_t>(_owner->get_instance_id()));
	_private_failed = !_entity.valid();
}

void EventCore::release_idle_entity() {
	if (_entity.valid() && !is_running()) {
		_entity.release();
	}
}

EventCanceler EventCore::start(const Ref<AmplitudeEventRef> &event) {
	AmplitudeService &service = AmplitudeService::get();
	ListenerCore::warn_if_none();

	const EventHandle event_handle = event.is_valid() ? amplitude_refs::resolve_event(*event.ptr()) : nullptr;
	if (event_handle == nullptr || amEngine == nullptr) {
		return EventCanceler();
	}
	const Entity *target = nullptr;
	EntityCore *ancestor = find_ancestor_entity(_owner);
	if (ancestor != nullptr && ancestor->valid()) {
		target = &ancestor->sdk();
	} else if (ancestor == nullptr && _entity.valid()) {
		target = &_entity.sdk();
	} else if (service.global_entity().Valid()) {
		// The entity pool is exhausted, or the ancestor entity is not valid: the event still runs, without the
		// node's position.
		target = &service.global_entity();
	}
	const EventCanceler canceler = target != nullptr ? amEngine->Trigger(event_handle, *target) : EventCanceler();
	// An event starts even when its sounds are not loaded: it only tells something when no bank is loading.
	if (canceler.Valid() && !service.banks().has_pending()) {
		service.banks().note_played(Playable::Event, event_handle->GetId());
	}
	return canceler;
}

Ref<AmplitudeEventHandle> EventCore::trigger_now(const Ref<AmplitudeEventRef> &event) {
	const EventCanceler canceler = start(event);
	if (!canceler.Valid()) {
		UtilityFunctions::push_warning("[Amplitude] AmplitudeEvent: the engine did not trigger the event");
		return Ref<AmplitudeEventHandle>();
	}
	Ref<AmplitudeEventHandle> handle = AmplitudeEventHandle::wrap(canceler);
	if (handle.is_null()) {
		return handle;
	}
	connect_handle(handle);
	return handle;
}

Ref<AmplitudeEventHandle> EventCore::defer() {
	Ref<AmplitudeEventHandle> handle = AmplitudeEventHandle::pending();
	connect_handle(handle);
	_pending.enqueue(handle);
	return handle;
}

void EventCore::fire_pending(const Ref<AmplitudeEventRef> &event) {
	const uint64_t owner_id = _owner->get_instance_id();
	// A handler of "triggered" or "finished" may stop the engine in the middle of the loop. The handles still to
	// fire were already taken out of the queue: they are bound to an invalid canceler, so each one reports
	// finished(aborted) instead of waiting for a restart.
	for (const Ref<AmplitudeEventHandle> &handle : _pending.take_all()) {
		if (handle->is_cancelled_pending()) {
			continue;
		}
		const EventCanceler canceler = AmplitudeService::get().is_running() ? start(event) : EventCanceler();
		// An invalid canceler finishes the handle (aborted): it reaches the owner as finished.
		handle->bind(canceler);
		if (canceler.Valid() && owner_alive(owner_id)) {
			_owner->emit_signal("triggered", handle);
		}
		if (!owner_alive(owner_id)) {
			return;
		}
	}
	release_idle_entity();
}

void EventCore::cancel_all() {
	const uint64_t owner_id = _owner->get_instance_id();
	const std::vector<Ref<AmplitudeEventHandle>> handles = _handles;
	for (const Ref<AmplitudeEventHandle> &handle : handles) {
		if (handle->is_done()) {
			continue;
		}
		handle->cancel();
		if (!owner_alive(owner_id)) {
			return;
		}
	}
}

bool EventCore::is_running() const {
	for (const Ref<AmplitudeEventHandle> &handle : _handles) {
		if (handle->is_active()) {
			return true;
		}
	}
	return false;
}

void EventCore::exit_tree(bool cancel) {
	const uint64_t owner_id = _owner->get_instance_id();
	// Pending triggers cannot fire without the node in the tree.
	const std::vector<Ref<AmplitudeEventHandle>> handles = _handles;
	for (const Ref<AmplitudeEventHandle> &handle : handles) {
		if (_pending.contains(handle)) {
			handle->cancel();
			if (!owner_alive(owner_id)) {
				return;
			}
		}
	}
	const bool abort = cancel || _entity.valid();
	for (const Ref<AmplitudeEventHandle> &handle : handles) {
		if (_pending.contains(handle)) {
			continue;
		}
		if (handle->is_done()) {
			// Already cancelled: its finished arrives on its own.
			if (!abort) {
				disconnect_handle(handle);
				_handles.erase(std::remove(_handles.begin(), _handles.end(), handle), _handles.end());
			}
			continue;
		}
		if (abort) {
			// Abort() reports finished(aborted) through the callback: it reaches the owner as finished.
			handle->cancel();
		} else {
			disconnect_handle(handle);
			_handles.erase(std::remove(_handles.begin(), _handles.end(), handle), _handles.end());
		}
	}
	// The stopped voices' tails must not see their entity recycled right away.
	AmplitudeService::get().node_entities().hand_off(_entity, true);
	_private_failed = false;
}

void EventCore::engine_stopping() {
	const uint64_t owner_id = _owner->get_instance_id();
	std::vector<Ref<AmplitudeEventHandle>> running;
	for (const Ref<AmplitudeEventHandle> &handle : _handles) {
		if (!_pending.contains(handle)) {
			disconnect_handle(handle);
			running.push_back(handle);
		}
	}
	for (const Ref<AmplitudeEventHandle> &handle : running) {
		_handles.erase(std::remove(_handles.begin(), _handles.end(), handle), _handles.end());
	}
	_entity.release();
	_private_failed = false;
	for (const Ref<AmplitudeEventHandle> &handle : running) {
		_owner->emit_signal("finished", handle, true);
		if (!owner_alive(owner_id)) {
			return;
		}
	}
}

Node *EventCore::entity_owner() const {
	if (Node *ancestor = find_ancestor_entity_node(_owner)) {
		return ancestor;
	}
	return _entity.valid() ? _owner : nullptr;
}

Dictionary EventCore::spatial_state() const {
	if (EntityCore *ancestor = find_ancestor_entity(_owner)) {
		return ancestor->spatial_state();
	}
	return _entity.spatial_state();
}

void EventCore::on_handle_finished(bool aborted, int64_t handle_id) {
	Ref<AmplitudeEventHandle> handle;
	for (const Ref<AmplitudeEventHandle> &item : _handles) {
		if (static_cast<int64_t>(item->get_instance_id()) == handle_id) {
			handle = item;
			break;
		}
	}
	if (handle.is_null()) {
		return;
	}
	_handles.erase(std::remove(_handles.begin(), _handles.end(), handle), _handles.end());
	_pending.cancel(handle);
	disconnect_handle(handle);
	// The pool slot goes back before handlers run (a handler may trigger again).
	release_idle_entity();
	_owner->emit_signal("finished", handle, aborted);
}

} // namespace godot
