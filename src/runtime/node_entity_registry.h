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

#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/variant/vector3.hpp>

#include <SparkyStudios/Audio/Amplitude/Amplitude.h>

#include <cstdint>
#include <memory>
#include <vector>

namespace godot {

/// Hidden SDK entities for Amplitude.play / play_on / trigger_event. Owned by AmplitudeService. Main thread only.
///
/// Entity ids: a registry entity gets kIdBase | counter. Bit 63 is the RefCounted flag of a Godot ObjectID,
/// and nodes are never RefCounted, so node entities (instance id) cannot collide with it; the counter never
/// reaches the all-ones value of the global entity (AmplitudeService::kGlobalEntityId). A counter (not the
/// instance id) also means a stale release for a dropped entity can never hit a newer entity of the same node.
///
/// A node that is, or has an ancestor that is, an AmplitudeEntity2D/3D is served by that entity and gets no record.
/// Emitter and Event nodes never lend their private entity (it can be released under an API user at any time).
/// Nothing is cached across calls: the entity is resolved at every acquire().
///
/// A record is reference-counted by what runs on its entity, independently of any script handle:
///  - a channel adds a ref with acquire(), and track_channel() releases it when the SDK delivers Stop;
///  - an event adds a ref with acquire(), and track_event() releases it from tick() once the event is over and no
///    channel plays on the entity any more (the handle owns OnFinish, so it is not used here).
/// When the node is freed or leaves the tree the record becomes an orphan: the entity is kept (a sound may still
/// play on it, and an Entity-scope sound must not see its slot recycled) but no longer follows the node. It is
/// released when its last ref goes. A re-acquire right after a release may need a second pool slot until the
/// deferred removal of the first one drains.
class NodeEntityRegistry {
public:
	static constexpr uint64_t kIdBase = 1ULL << 63;

	/// What acquire() handed out.
	struct Lease {
		/// Registry entity id to pass to release()/track_*(); 0 when the entity is not registry-owned.
		uint64_t id = 0;
	};

	NodeEntityRegistry();
	~NodeEntityRegistry();
	NodeEntityRegistry(const NodeEntityRegistry &) = delete;
	NodeEntityRegistry &operator=(const NodeEntityRegistry &) = delete;

	/// The entity for a node (inside the tree). When the registry owns it, one reference is added. Falls back to the
	/// global entity when the entity pool is exhausted (error already logged).
	const SparkyStudios::Audio::Amplitude::Entity &acquire(Node *node, Lease *out_lease = nullptr);

	/// A temporary entity at a fixed Godot-space position (no node). One reference is added.
	const SparkyStudios::Audio::Amplitude::Entity &acquire_at(const Vector3 &position, Lease *out_lease = nullptr);

	/// The entity a node would use right now (ancestor-or-self entity node, or its hidden entity), or nullptr.
	const SparkyStudios::Audio::Amplitude::Entity *find(Node *node) const;

	/// Releases the reference of a channel: when the SDK delivers its Stop (main thread, session-safe).
	void track_channel(uint64_t entity_id, const SparkyStudios::Audio::Amplitude::Channel &channel);
	/// Releases the reference of an event once it is over (polled by tick()).
	void track_event(uint64_t entity_id, const SparkyStudios::Audio::Amplitude::EventCanceler &canceler);

	/// An owner's exit path (entity node, emitter or event node leaving the tree): while voices still play on the
	/// entity (fading, detached, or started by play_on), the SDK entity moves into an orphan record that keeps it,
	/// frozen at its last transform, until no channel plays on it any more (polled by tick()); otherwise it is
	/// released (deferred or immediate). The slot would be recycled under live voices otherwise. Returns true when
	/// the entity was handed over. Does nothing for an invalid core.
	bool hand_off(EntityCore &core, bool deferred_release);

	/// A node re-creates the entity with the SDK id of an orphan record: the caller first takes the live SDK entity
	/// (Engine::GetEntity), then the record is dropped without removing it. AddEntity is never called while the orphan
	/// holds the slot.
	/// Returns true when an orphan record held that id (the caller must already hold the live SDK entity).
	bool reclaim(uint64_t sdk_entity_id);

	/// Drops one reference. At zero the entity is released (deferred, so a voice that was just stopped does not see
	/// its slot recycled). Unknown ids are ignored.
	void release(uint64_t entity_id);

	/// Pushes the global transform of every live node, orphans the entities of freed nodes, and releases the
	/// references of finished events.
	void tick();

	/// Engine stopping: removes every entity right away.
	void release_all();

	size_t size() const { return _records.size(); }

	/// The spatial state (EntityCore::spatial_state) of every adopted orphan that still holds an entity. Test hook.
	Array adopted_spatial_states() const;

private:
	struct Record;

	Record *find_by_node(uint64_t node_id) const;
	Record *find_by_entity(uint64_t entity_id) const;
	Record *create_record(uint64_t node_id);
	void finish_channel(uint64_t entity_id, uint64_t token);
	void drop(Record *record, bool immediate);
	static void push_transform(Node *node, EntityCore &core);

	std::vector<std::unique_ptr<Record>> _records;
	uint64_t _counter = 0;
};

} // namespace godot
