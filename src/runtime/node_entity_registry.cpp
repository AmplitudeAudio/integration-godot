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

#include "runtime/node_entity_registry.h"

#include "runtime/amplitude_service.h"
#include "scene/amplitude_entity_node.h"
#include "scene/scene_transforms.h"
#include "types/callback_state.h"

#include <godot_cpp/classes/node2d.hpp>
#include <godot_cpp/classes/node3d.hpp>
#include <godot_cpp/core/object.hpp>
#include <godot_cpp/variant/transform3d.hpp>

#include <algorithm>
#include <utility>

using amplitude_godot::AmplitudeService;
using amplitude_godot::CallbackState;
namespace am = SparkyStudios::Audio::Amplitude;

namespace godot {

struct NodeEntityRegistry::Record {
	/// Instance id of the node the entity follows; 0 for a positioned entity (no node).
	uint64_t node_id = 0;
	uint64_t entity_id = 0;
	int refs = 0;
	/// The node is gone: the entity stays until its last ref, without following anything.
	bool orphan = false;
	/// The entity came from an exiting owner (hand_off): held by one ref until its channels are gone.
	bool adopted = false;
	EntityCore core{ nullptr };
	std::vector<am::EventCanceler> events;
	/// One watch per tracked channel. The SDK Stop callback only carries the token.
	struct ChannelWatch {
		uint64_t token = 0;
		std::shared_ptr<CallbackState> state;
		am::Channel channel;
		/// Ticks since tracking started: a channel that has only just been played may not report a state yet.
		int age = 0;
	};
	std::vector<ChannelWatch> channel_states;
};

namespace {

/// The AmplitudeEntity2D/3D core the node uses: itself, else its nearest entity ancestor. Emitter and Event
/// nodes are deliberately not considered: their private entity is released under the owner's feet.
EntityCore *amplitude_entity_core(Node *p_node) {
	if (auto *n = Object::cast_to<AmplitudeEntity3D>(p_node)) {
		return n->get_entity_core();
	}
	if (auto *n = Object::cast_to<AmplitudeEntity2D>(p_node)) {
		return n->get_entity_core();
	}
	return find_ancestor_entity(p_node);
}

} // namespace

NodeEntityRegistry::NodeEntityRegistry() = default;

NodeEntityRegistry::~NodeEntityRegistry() = default;

NodeEntityRegistry::Record *NodeEntityRegistry::find_by_node(uint64_t p_node_id) const {
	for (const std::unique_ptr<Record> &record : _records) {
		if (!record->orphan && record->node_id == p_node_id) {
			return record.get();
		}
	}
	return nullptr;
}

NodeEntityRegistry::Record *NodeEntityRegistry::find_by_entity(uint64_t p_entity_id) const {
	for (const std::unique_ptr<Record> &record : _records) {
		if (record->entity_id == p_entity_id) {
			return record.get();
		}
	}
	return nullptr;
}

void NodeEntityRegistry::push_transform(Node *p_node, EntityCore &p_core) {
	if (!p_node->is_inside_tree()) {
		return;
	}
	const float units = amplitude_godot::scene_units_per_meter();
	if (auto *n3 = Object::cast_to<Node3D>(p_node)) {
		p_core.push_transform_3d(n3->get_global_transform(), units);
	} else if (auto *n2 = Object::cast_to<Node2D>(p_node)) {
		p_core.push_transform_2d(n2->get_global_transform(), 0.0f, units);
	}
}

NodeEntityRegistry::Record *NodeEntityRegistry::create_record(uint64_t p_node_id) {
	auto created = std::make_unique<Record>();
	created->node_id = p_node_id;
	created->entity_id = kIdBase | (++_counter);
	created->core.create(created->entity_id);
	if (!created->core.valid()) {
		return nullptr; // pool exhausted: one error logged by the core
	}
	_records.push_back(std::move(created));
	return _records.back().get();
}

const am::Entity &NodeEntityRegistry::acquire(Node *p_node, Lease *p_out_lease) {
	Lease lease;
	const am::Entity *result = &AmplitudeService::get().global_entity();
	if (p_node != nullptr && AmplitudeService::get().is_running()) {
		EntityCore *shared = amplitude_entity_core(p_node);
		if (shared != nullptr && shared->valid()) {
			result = &shared->sdk();
		} else {
			const uint64_t node_id = static_cast<uint64_t>(p_node->get_instance_id());
			Record *record = find_by_node(node_id);
			if (record == nullptr && (record = create_record(node_id)) != nullptr) {
				push_transform(p_node, record->core);
			}
			// Without a record the entity pool is exhausted: play without the node's position.
			if (record != nullptr) {
				record->refs++;
				lease.id = record->entity_id;
				result = &record->core.sdk();
			}
		}
	}
	if (p_out_lease != nullptr) {
		*p_out_lease = lease;
	}
	return *result;
}

const am::Entity &NodeEntityRegistry::acquire_at(const Vector3 &p_position, Lease *p_out_lease) {
	Lease lease;
	const am::Entity *result = &AmplitudeService::get().global_entity();
	if (AmplitudeService::get().is_running()) {
		if (Record *record = create_record(0)) {
			record->core.push_transform_3d(Transform3D(Basis(), p_position), amplitude_godot::scene_units_per_meter());
			record->refs++;
			lease.id = record->entity_id;
			result = &record->core.sdk();
		}
	}
	if (p_out_lease != nullptr) {
		*p_out_lease = lease;
	}
	return *result;
}

const am::Entity *NodeEntityRegistry::find(Node *p_node) const {
	if (p_node == nullptr) {
		return nullptr;
	}
	EntityCore *shared = amplitude_entity_core(p_node);
	if (shared != nullptr && shared->valid()) {
		return &shared->sdk();
	}
	const Record *record = find_by_node(static_cast<uint64_t>(p_node->get_instance_id()));
	return record != nullptr ? &record->core.sdk() : nullptr;
}

void NodeEntityRegistry::track_channel(uint64_t p_entity_id, const am::Channel &p_channel) {
	Record *record = find_by_entity(p_entity_id);
	if (record == nullptr) {
		return;
	}
	AmplitudeService &service = AmplitudeService::get();
	const auto state = std::make_shared<CallbackState>(service.session());
	const uint64_t token = service.callbacks().add(state);
	state->attach([this, p_entity_id, token](int) { finish_channel(p_entity_id, token); });
	record->channel_states.push_back(Record::ChannelWatch{ token, state, p_channel, 0 });
	// Like every SDK callback, it carries only the token: it is dropped when the state or the session is gone.
	p_channel.On(am::eChannelEvent_Stop, [token](am::ChannelEventInfo) {
		AmplitudeService::get().post_callback(token, 0);
	});
}

void NodeEntityRegistry::finish_channel(uint64_t p_entity_id, uint64_t p_token) {
	Record *record = find_by_entity(p_entity_id);
	if (record == nullptr) {
		return;
	}
	auto &states = record->channel_states;
	const auto it = std::find_if(states.begin(), states.end(), [p_token](const auto &p_item) { return p_item.token == p_token; });
	if (it == states.end()) {
		return;
	}
	// The state is running this very callback: keep it alive until the callback returns.
	const std::shared_ptr<CallbackState> keep = it->state;
	states.erase(it);
	AmplitudeService::get().callbacks().remove(p_token);
	release(p_entity_id);
}

void NodeEntityRegistry::track_event(uint64_t p_entity_id, const am::EventCanceler &p_canceler) {
	if (Record *record = find_by_entity(p_entity_id)) {
		record->events.push_back(p_canceler);
	}
}

bool NodeEntityRegistry::hand_off(EntityCore &p_core, bool p_deferred_release) {
	if (!p_core.valid()) {
		return false;
	}
	if (AmplitudeService::get().is_running() && p_core.sdk().GetActiveChannelCount() > 0) {
		auto adopted = std::make_unique<Record>();
		adopted->entity_id = kIdBase | (++_counter);
		adopted->orphan = true;
		adopted->adopted = true;
		adopted->refs = 1;
		if (p_core.move_entity_to(adopted->core)) {
			_records.push_back(std::move(adopted));
			return true;
		}
	}
	if (p_deferred_release) {
		p_core.release_deferred();
	} else {
		p_core.release();
	}
	return false;
}

namespace {

/// Channel::IsValidStateId() is private: the engine lookup by channel id is its public equivalent (the state of a
/// recycled channel carries a different id, so a stale handle is not found).
bool is_live_channel(const am::Channel &p_channel) {
	return amEngine != nullptr && amEngine->GetChannel(p_channel.GetId()).Valid();
}

} // namespace

bool NodeEntityRegistry::reclaim(uint64_t p_sdk_entity_id) {
	for (auto it = _records.begin(); it != _records.end(); ++it) {
		Record &record = **it;
		if (record.adopted && record.core.valid() && record.core.sdk().GetId() == static_cast<am::AmEntityID>(p_sdk_entity_id)) {
			for (const auto &item : record.channel_states) {
				AmplitudeService::get().callbacks().remove(item.token);
			}
			record.core.forget();
			_records.erase(it);
			return true;
		}
	}
	return false;
}

Array NodeEntityRegistry::adopted_spatial_states() const {
	Array states;
	for (const auto &record : _records) {
		if (record->adopted && record->core.valid()) {
			states.push_back(record->core.spatial_state());
		}
	}
	return states;
}

void NodeEntityRegistry::release(uint64_t p_entity_id) {
	Record *record = find_by_entity(p_entity_id);
	if (record != nullptr && --record->refs <= 0) {
		drop(record, false);
	}
}

void NodeEntityRegistry::drop(Record *p_record, bool p_immediate) {
	for (const auto &item : p_record->channel_states) {
		AmplitudeService::get().callbacks().remove(item.token);
	}
	// An adopted record owns an entity that is already past its voices: release it right away.
	if (p_immediate || p_record->adopted) {
		p_record->core.release();
	} else {
		p_record->core.release_deferred();
	}
	_records.erase(std::find_if(_records.begin(), _records.end(),
								[p_record](const std::unique_ptr<Record> &p_item) { return p_item.get() == p_record; }));
}

void NodeEntityRegistry::tick() {
	for (size_t i = 0; i < _records.size();) {
		Record *record = _records[i].get();
		if (!record->orphan && record->node_id != 0) {
			Node *node = Object::cast_to<Node>(ObjectDB::get_instance(record->node_id));
			if (node == nullptr || !node->is_inside_tree()) {
				record->orphan = true;
			} else {
				push_transform(node, record->core);
			}
		}
		// Defensive fallback for an SDK bug: ChannelInternalState::On returns early for virtual channels, so their
		// Stop callback never fires and the ref would leak. Poll the tracked channels and release the ones the SDK no
		// longer considers playing (invalid or Stopped), after a few ticks so a fresh channel is not mistaken for one.
		{
			std::vector<uint64_t> finished;
			for (Record::ChannelWatch &watch : record->channel_states) {
				if (++watch.age >= 3 && (!watch.channel.Valid() || !is_live_channel(watch.channel) || watch.channel.GetPlaybackState() == am::eChannelPlaybackState_Stopped)) {
					finished.push_back(watch.token);
				}
			}
			if (!finished.empty()) {
				const uint64_t entity_id = record->entity_id;
				for (const uint64_t token : finished) {
					finish_channel(entity_id, token);
				}
				// finish_channel may have dropped the record.
				if (find_by_entity(entity_id) == nullptr) {
					continue;
				}
			}
		}
		// An event's ref goes once it is over and nothing plays on the entity any more: the sounds it started
		// outlive it, and an Entity-scope sound must not see its slot recycled.
		if (!record->events.empty() && record->core.valid() && record->core.sdk().GetActiveChannelCount() == 0) {
			const size_t before = record->events.size();
			record->events.erase(std::remove_if(record->events.begin(), record->events.end(),
												[](const am::EventCanceler &p_canceler) {
													const std::shared_ptr<am::EventInstance> event = p_canceler.Valid() ? p_canceler.GetEvent() : nullptr;
													return event == nullptr || !event->IsRunning();
												}),
								 record->events.end());
			record->refs -= static_cast<int>(before - record->events.size());
		}
		if (record->adopted && (!record->core.valid() || record->core.sdk().GetActiveChannelCount() == 0)) {
			record->refs = 0;
		}
		if (record->refs <= 0) {
			drop(record, false);
			continue;
		}
		++i;
	}
}

void NodeEntityRegistry::release_all() {
	while (!_records.empty()) {
		drop(_records.back().get(), true);
	}
}

} // namespace godot
