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

#include "scene/entity_core.h"

#include "runtime/amplitude_service.h"
#include "runtime/coordinates_godot.h"
#include "runtime/node_entity_registry.h"
#include "runtime/spatial_runtime.h"
#include "scene/amplitude_entity_node.h"
#include "scene/scene_transforms.h"
#include "scene/spatial_convert.h"

#include <godot_cpp/variant/utility_functions.hpp>

namespace godot {

// godot::Engine would otherwise shadow the SDK engine type.
using AmEngine = SparkyStudios::Audio::Amplitude::Engine;
using namespace SparkyStudios::Audio::Amplitude;

// The owner is only needed by borrowers; kept in the signature for the shared node interface.
EntityCore::EntityCore(Node *owner) :
		m_owner(owner) {}

EntityCore::~EntityCore() {
	unregister_source(false);
	unregister_target();
}

bool EntityCore::OcclusionAdapter::is_occlusion_active() const {
	return m_core.m_entity.Valid() && amplitude_godot::AmplitudeService::get().is_running() && m_core.m_entity.GetActiveChannelCount() > 0;
}

void EntityCore::OcclusionAdapter::apply_occlusion(float obstruction, float occlusion) {
	if (!m_core.m_entity.Valid() || !amplitude_godot::AmplitudeService::get().is_running()) {
		return;
	}
	m_core.m_entity.SetObstruction(obstruction);
	m_core.m_entity.SetOcclusion(occlusion);
}

void EntityCore::register_source() {
	using amplitude_godot::AmplitudeService;
	if (m_sources != nullptr || !m_entity.Valid() || m_owner == nullptr || m_mode == amplitude_godot::spatial::ObstructionMode::None) {
		return;
	}
	if (m_entity.GetId() == static_cast<AmEntityID>(AmplitudeService::kGlobalEntityId)) {
		return;
	}
	m_sources = &AmplitudeService::get().spatial().sources();
	m_sources->add_source(&m_occlusion);
}

void EntityCore::unregister_source(bool write_zero) {
	if (m_sources == nullptr) {
		return;
	}
	m_sources->remove_source(&m_occlusion);
	m_sources = nullptr;
	if (write_zero) {
		m_occlusion.apply_occlusion(0.0f, 0.0f);
	}
}

void EntityCore::set_obstruction(amplitude_godot::spatial::ObstructionMode mode, uint32_t mask) {
	m_mask = mask;
	if (mode == m_mode) {
		return;
	}
	m_mode = mode;
	// Mode None keeps the source registered: the processor treats it as ineligible and smooths its values back to 0.
	// Registration ends in release, release_deferred, forget and the destructor.
	if (mode != amplitude_godot::spatial::ObstructionMode::None) {
		register_source();
	}
}

void EntityCore::register_target() {
	using amplitude_godot::AmplitudeService;
	if (m_targets != nullptr || !m_entity.Valid()) {
		return;
	}
	// The global entity and nothing else stays out: it has no place in the world.
	if (m_entity.GetId() == static_cast<AmEntityID>(AmplitudeService::kGlobalEntityId)) {
		return;
	}
	m_targets = &AmplitudeService::get().spatial().targets();
	m_targets->add_target(&m_target);
}

void EntityCore::unregister_target() {
	if (m_targets != nullptr) {
		m_targets->remove_target(&m_target);
		m_targets = nullptr;
	}
}

void EntityCore::Target::apply_room(uint64_t room_id) {
	if (!m_core.m_entity.Valid() || amEngine == nullptr) {
		return;
	}
	m_core.m_entity.SetRoom(room_id != 0 ? amEngine->GetRoom(static_cast<AmRoomID>(room_id)) : Room());
}

void EntityCore::Target::apply_environment_factor(uint64_t env_id, float factor) {
	if (!m_core.m_entity.Valid()) {
		return;
	}
	m_core.m_entity.SetEnvironmentFactor(static_cast<AmEnvironmentID>(env_id), factor);
}

void EntityCore::create(uint64_t id) {
	// AddEntity returns an entity that still exists for the same id: finish its removal first.
	flush_deferred();
	if (m_entity.Valid()) {
		return;
	}
	if (amEngine == nullptr) {
		return;
	}
	// The same node may re-enter the tree while an orphaned entity of its previous stay still plays: take that live
	// SDK entity over first (AddEntity would fail on a full pool, the orphan still holds its slot), then drop the
	// orphan record without removing it.
	Entity orphan = amEngine->GetEntity(static_cast<AmEntityID>(id));
	if (orphan.Valid() && amplitude_godot::AmplitudeService::get().node_entities().reclaim(id)) {
		m_entity = orphan;
	} else {
		m_entity = amEngine->AddEntity(static_cast<AmEntityID>(id));
	}
	if (!m_entity.Valid()) {
		UtilityFunctions::push_error("[Amplitude] Cannot create the entity: the entity pool is exhausted (increase game.entities in the engine config).");
		return;
	}
	m_entity.SetDirectivity(m_directivity, m_sharpness);
	register_target();
	register_source();
}

void EntityCore::remove_deferred(Deferred &deferred) {
	using amplitude_godot::AmplitudeService;
	const AmplitudeService &service = AmplitudeService::get();
	// The state memory of an older session is gone: never touch it.
	if (service.is_running() && service.session() == deferred.session && amEngine != nullptr && deferred.entity.Valid()) {
		amEngine->RemoveEntity(&deferred.entity);
	}
	// Clear it even when removed: the pool slot may be handed out again for the same id.
	deferred.entity.Clear();
}

void EntityCore::flush_deferred() {
	if (m_deferred != nullptr) {
		remove_deferred(*m_deferred);
		m_deferred.reset();
	}
}

void EntityCore::release_deferred() {
	flush_deferred();
	if (!m_entity.Valid()) {
		return;
	}
	unregister_source(true);
	unregister_target();
	m_deferred = std::make_shared<Deferred>();
	m_deferred->entity = m_entity;
	m_deferred->session = amplitude_godot::AmplitudeService::get().session();
	m_entity.Clear();
	const std::shared_ptr<Deferred> pending = m_deferred;
	amplitude_godot::AmplitudeService::get().post([pending]() { remove_deferred(*pending); });
}

void EntityCore::release() {
	flush_deferred();
	unregister_source(true);
	unregister_target();
	if (m_entity.Valid()) {
		if (amEngine != nullptr) {
			amEngine->RemoveEntity(m_entity.GetId());
		}
		m_entity.Clear();
	}
}

bool EntityCore::move_entity_to(EntityCore &dest) {
	flush_deferred();
	if (!m_entity.Valid() || dest.m_entity.Valid()) {
		return false;
	}
	unregister_target();
	dest.m_entity = m_entity;
	m_entity.Clear();
	// The destination keeps the entity where it was last seen.
	dest.m_target.set_location(m_target.spatial_location());
	dest.register_target();
	// The occlusion source moves with the entity, keeping its values so they smooth down to 0 instead of snapping. The
	// destination has no owner node: the caster finds nothing to cast for, so the source goes ineligible and releases.
	dest.m_mode = m_mode;
	dest.m_mask = m_mask;
	if (m_sources != nullptr) {
		m_sources->replace_source(&m_occlusion, &dest.m_occlusion);
		dest.m_sources = m_sources;
		m_sources = nullptr;
	}
	return true;
}

void EntityCore::forget() {
	unregister_source(false);
	unregister_target();
	m_entity.Clear();
}

bool EntityCore::valid() const {
	return m_entity.Valid();
}

Entity &EntityCore::sdk() {
	return m_entity;
}

const Entity &EntityCore::sdk() const {
	return m_entity;
}

void EntityCore::push_transform_3d(const Transform3D &xform, float units_per_meter) {
	m_target.set_location(to_spatial(xform.origin, units_per_meter));
	if (!m_entity.Valid()) {
		return;
	}
	m_entity.SetLocation(amplitude_godot::to_am_position(xform.origin, units_per_meter));
	m_entity.SetOrientation(amplitude_godot::to_am_orientation(xform.basis));
}

void EntityCore::push_transform_2d(const Transform2D &xform, float depth, float units_per_meter) {
	m_target.set_location(to_spatial_2d(xform.columns[2], depth, units_per_meter));
	if (!m_entity.Valid()) {
		return;
	}
	m_entity.SetLocation(amplitude_godot::scene_position(xform, depth, units_per_meter));
	m_entity.SetOrientation(amplitude_godot::scene_orientation(xform));
}

void EntityCore::set_directivity(float directivity, float sharpness) {
	m_directivity = directivity;
	m_sharpness = sharpness;
	if (m_entity.Valid()) {
		m_entity.SetDirectivity(m_directivity, m_sharpness);
	}
}

Dictionary EntityCore::spatial_state() const {
	Dictionary state;
	const bool live = m_entity.Valid() && amplitude_godot::AmplitudeService::get().is_running();
	state["valid"] = live;
	state["room_id"] = static_cast<int64_t>(0);
	state["obstruction"] = 0.0;
	state["occlusion"] = 0.0;
	Dictionary factors;
	if (live) {
		const Room room = m_entity.GetRoom();
		state["room_id"] = static_cast<int64_t>(room.Valid() ? room.GetId() : 0);
		state["obstruction"] = static_cast<double>(m_entity.GetObstruction());
		state["occlusion"] = static_cast<double>(m_entity.GetOcclusion());
		for (const auto &[env_id, factor] : m_entity.GetEnvironments()) {
			factors[static_cast<int64_t>(env_id)] = static_cast<double>(factor);
		}
	}
	state["env_factors"] = factors;
	return state;
}

EntityCore *find_ancestor_entity(Node *from) {
	if (from == nullptr) {
		return nullptr;
	}
	for (Node *node = from->get_parent(); node != nullptr; node = node->get_parent()) {
		if (auto *e3 = Object::cast_to<AmplitudeEntity3D>(node)) {
			return e3->get_entity_core();
		}
		if (auto *e2 = Object::cast_to<AmplitudeEntity2D>(node)) {
			return e2->get_entity_core();
		}
	}
	return nullptr;
}

} // namespace godot
