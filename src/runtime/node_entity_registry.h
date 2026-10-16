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

#include <SparkyStudios/Audio/Amplitude/Amplitude.h>

#include <cstdint>
#include <memory>
#include <vector>

namespace godot {

/// Hidden SDK entities for Amplitude.play_on / trigger_event on nodes that are not Amplitude entity nodes.
/// Owned by AmplitudeService. Main thread only.
///
/// Entity ids: a registry entity gets kIdBase | counter. Bit 63 is the RefCounted flag of a Godot ObjectID,
/// and nodes are never RefCounted, so node entities (instance id) cannot collide with it; the counter never
/// reaches the all-ones value of the global entity (AmplitudeService::kGlobalEntityId). A counter (not the
/// instance id) also means a stale release for a dropped entity can never hit a newer entity of the same node.
///
/// A node that is, or has an ancestor that is, an Amplitude entity node (Entity, Emitter or Event) is served by that
/// entity instead and gets no record. Nothing here is cached across calls: the entity is resolved at every acquire().
class NodeEntityRegistry {
public:
	static constexpr uint64_t kIdBase = 1ULL << 63;

	/// What acquire() handed out.
	struct Lease {
		/// Registry entity id to pass to release(); 0 when the entity belongs to an Amplitude node (or is global).
		uint64_t id = 0;
		/// The resolved entity is owned by the node itself (it disappears when the node leaves the tree).
		bool owned_by_node = false;
	};

	NodeEntityRegistry() = default;
	NodeEntityRegistry(const NodeEntityRegistry &) = delete;
	NodeEntityRegistry &operator=(const NodeEntityRegistry &) = delete;

	/// The entity for the node (inside the tree). When the registry owns it, one reference is added: pair it with
	/// release(). Falls back to the global entity when the entity pool is exhausted (error already logged).
	const SparkyStudios::Audio::Amplitude::Entity &acquire(Node *node, Lease *out_lease = nullptr);

	/// The entity the node would use right now, or nullptr; never creates one.
	const SparkyStudios::Audio::Amplitude::Entity *find(Node *node, bool *out_owned_by_node = nullptr) const;

	/// Drops one reference of a registry entity. At zero the entity is released (deferred) so a voice that was just
	/// stopped does not see its slot recycled. Unknown ids are ignored.
	void release(uint64_t entity_id);

	/// Pushes the global transform of every node; drops (and cancels the events of) entities whose node was freed or
	/// left the tree.
	void tick();

	/// Engine stopping: removes every entity right away.
	void release_all();

	size_t size() const { return _records.size(); }

private:
	struct Record {
		uint64_t node_id = 0;
		uint64_t entity_id = 0;
		int refs = 0;
		EntityCore core{ nullptr };
	};

	Record *find_by_node(uint64_t node_id) const;
	static void push_transform(Node *node, EntityCore &core);

	std::vector<std::unique_ptr<Record>> _records;
	uint64_t _counter = 0;
};

} // namespace godot
