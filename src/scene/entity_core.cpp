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
#include "scene/amplitude_entity_node.h"
#include "scene/scene_transforms.h"

#include <godot_cpp/variant/utility_functions.hpp>

namespace godot {

// godot::Engine would otherwise shadow the SDK engine type.
using AmEngine = SparkyStudios::Audio::Amplitude::Engine;
using namespace SparkyStudios::Audio::Amplitude;

// The owner is only needed by borrowers; kept in the signature for the shared node interface.
EntityCore::EntityCore(Node *) {}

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
	m_deferred = std::make_shared<Deferred>();
	m_deferred->entity = m_entity;
	m_deferred->session = amplitude_godot::AmplitudeService::get().session();
	m_entity.Clear();
	const std::shared_ptr<Deferred> pending = m_deferred;
	amplitude_godot::AmplitudeService::get().post([pending]() { remove_deferred(*pending); });
}

void EntityCore::release() {
	flush_deferred();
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
	dest.m_entity = m_entity;
	m_entity.Clear();
	return true;
}

void EntityCore::forget() {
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
	if (!m_entity.Valid()) {
		return;
	}
	m_entity.SetLocation(amplitude_godot::to_am_position(xform.origin, units_per_meter));
	m_entity.SetOrientation(amplitude_godot::to_am_orientation(xform.basis));
}

void EntityCore::push_transform_2d(const Transform2D &xform, float depth, float units_per_meter) {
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
