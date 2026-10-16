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

#include "runtime/coordinates_godot.h"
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
	if (m_entity.Valid()) {
		return;
	}
	if (amEngine == nullptr) {
		return;
	}
	m_entity = amEngine->AddEntity(static_cast<AmEntityID>(id));
	if (!m_entity.Valid()) {
		UtilityFunctions::push_error("[Amplitude] Cannot create the entity: the entity pool is exhausted (increase game.entities in the engine config).");
		return;
	}
	m_entity.SetDirectivity(m_directivity, m_sharpness);
}

void EntityCore::release() {
	if (m_entity.Valid()) {
		if (amEngine != nullptr) {
			amEngine->RemoveEntity(m_entity.GetId());
		}
		m_entity.Clear();
	}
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
