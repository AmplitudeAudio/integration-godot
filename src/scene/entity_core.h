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

#include "scene/node_occlusion_source.h"
#include "spatial/occlusion_processor.h"
#include "spatial/spatial_processor.h"

#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/transform2d.hpp>
#include <godot_cpp/variant/transform3d.hpp>

#include <SparkyStudios/Audio/Amplitude/Amplitude.h>

#include <cstdint>
#include <memory>

namespace godot {

/// Owns one SDK Entity for a node. Not a Godot class. Main thread only.
/// Borrowers (emitters, events below an AmplitudeEntity) must not cache an EntityCore* or copy
/// sdk() across frames: the owner may release or be freed at any time. Re-resolve with
/// find_ancestor_entity() at each use.
/// The entity exists between create() and release() (or engine shutdown, see release()).
class EntityCore {
public:
	explicit EntityCore(Node *owner);
	~EntityCore();
	EntityCore(const EntityCore &) = delete;
	EntityCore &operator=(const EntityCore &) = delete;

	/// AddEntity. Pushes one error when the entity pool is exhausted; the core then stays invalid.
	void create(uint64_t id);
	/// RemoveEntity if created. Safe to call repeatedly. Also completes a pending release_deferred().
	void release();
	/// Like release(), but the SDK entity goes back to the pool at the next AmplitudeService::post drain, so a
	/// voice that was just stopped does not see its entity recycled. valid() is false right away. A create()
	/// or release() in between completes the removal first.
	void release_deferred();

	/// Moves the live SDK entity into dest (which must be empty), leaving this core invalid. False when there is
	/// nothing to move. Used to hand an entity over to the NodeEntityRegistry.
	bool move_entity_to(EntityCore &dest);
	/// Forgets the SDK entity without removing it: someone else took it over (see NodeEntityRegistry::reclaim()).
	void forget();

	bool valid() const;
	SparkyStudios::Audio::Amplitude::Entity &sdk();
	const SparkyStudios::Audio::Amplitude::Entity &sdk() const;

	void push_transform_3d(const Transform3D &xform, float units_per_meter);
	/// depth is the height of the 2D plane: Vector2(x, y) maps to Vector3(x, depth, y).
	void push_transform_2d(const Transform2D &xform, float depth, float units_per_meter);

	/// Applied right away when the entity is live; stored and applied by create() otherwise.
	void set_directivity(float directivity, float sharpness);

	/// The obstruction mode and mask the entity is cast with. The entity is an occlusion source while it is valid, has
	/// an owner node and the mode is not None. Setting None keeps it registered: its values smooth back to 0. Releasing
	/// the entity unregisters it and writes obstruction 0 / occlusion 0 when the entity is still live.
	void set_obstruction(amplitude_godot::spatial::ObstructionMode mode, uint32_t mask);

	/// {valid, room_id, obstruction, occlusion, env_factors: {env_id: factor}}, read back from the SDK entity.
	Dictionary spatial_state() const;

private:
	/// Makes the entity a target of the spatial processor. The location is stored by the transform pushes.
	class Target final : public amplitude_godot::spatial::SpatialTarget {
	public:
		explicit Target(EntityCore &core) :
				m_core(core) {}
		amplitude_godot::spatial::Vec3 spatial_location() const override { return m_location; }
		void apply_room(uint64_t room_id) override;
		void apply_environment_factor(uint64_t env_id, float factor) override;
		void set_location(const amplitude_godot::spatial::Vec3 &location) { m_location = location; }

	private:
		EntityCore &m_core;
		amplitude_godot::spatial::Vec3 m_location;
	};

	/// Lets the physics caster cast for the entity. The location is shared with the target.
	class OcclusionAdapter final : public NodeOcclusionSource {
	public:
		explicit OcclusionAdapter(EntityCore &core) :
				m_core(core) {}
		amplitude_godot::spatial::Vec3 occlusion_location() const override { return m_core.m_target.spatial_location(); }
		amplitude_godot::spatial::ObstructionMode obstruction_mode() const override { return m_core.m_mode; }
		bool is_occlusion_active() const override;
		void apply_occlusion(float obstruction, float occlusion) override;
		Node *occlusion_node() const override { return m_core.m_owner; }
		uint32_t obstruction_mask() const override { return m_core.m_mask; }

	private:
		EntityCore &m_core;
	};

	/// Registers the entity as an occlusion source when it is live, owned by a node and the mode is not None.
	void register_source();
	/// Safe at any time, including after the processor was cleared by an engine stop. write_zero resets the values
	/// of a live entity (only while the engine runs: nothing reaches the SDK once stopping began).
	void unregister_source(bool write_zero);

	/// Registers the live entity with the spatial processor (never the global entity). Idempotent.
	void register_target();
	/// Safe at any time, including after the processor was cleared by an engine stop.
	void unregister_target();

	struct Deferred {
		SparkyStudios::Audio::Amplitude::Entity entity;
		uint64_t session = 0;
	};
	/// Removes the deferred entity when its engine session is still live, and forgets it.
	static void remove_deferred(Deferred &deferred);
	void flush_deferred();

	SparkyStudios::Audio::Amplitude::Entity m_entity;
	/// An entity waiting for its deferred removal (shared with the posted task, which may outlive the owner).
	std::shared_ptr<Deferred> m_deferred;
	float m_directivity = 0.0f;
	float m_sharpness = 1.0f;
	Target m_target{ *this };
	Node *m_owner = nullptr;
	amplitude_godot::spatial::ObstructionMode m_mode = amplitude_godot::spatial::ObstructionMode::None;
	uint32_t m_mask = 0xFFFFFFFF;
	OcclusionAdapter m_occlusion{ *this };
	/// The processor the source was added to (same reasoning as m_targets).
	amplitude_godot::spatial::OcclusionProcessor *m_sources = nullptr;
	/// The processor the target was added to, so unregistering never needs the service (it may be gone at exit).
	amplitude_godot::spatial::SpatialProcessor *m_targets = nullptr;
};

/// The core of the nearest AmplitudeEntity2D/3D ancestor of from (from itself is not considered),
/// or nullptr.
EntityCore *find_ancestor_entity(Node *from);

} // namespace godot
