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
#include "scene/amplitude_emitter.h"
#include "scene/amplitude_entity_node.h"
#include "scene/amplitude_event.h"
#include "scene/emitter_core.h"
#include "scene/scene_transforms.h"

#include <godot_cpp/classes/node2d.hpp>
#include <godot_cpp/classes/node3d.hpp>
#include <godot_cpp/core/object.hpp>

#include <algorithm>

using amplitude_godot::AmplitudeService;
namespace am = SparkyStudios::Audio::Amplitude;

namespace godot {

namespace {

struct Resolution {
	const am::Entity *entity = nullptr;
	bool owned_by_node = false;
};

/// The core of the entity the node itself holds (an entity node, or an emitter/event with a private entity).
EntityCore *own_core(Node *p_node) {
	if (auto *n = Object::cast_to<AmplitudeEntity3D>(p_node)) {
		return n->get_entity_core();
	}
	if (auto *n = Object::cast_to<AmplitudeEntity2D>(p_node)) {
		return n->get_entity_core();
	}
	if (auto *n = Object::cast_to<AmplitudeEmitter3D>(p_node)) {
		return n->get_entity_core();
	}
	if (auto *n = Object::cast_to<AmplitudeEmitter2D>(p_node)) {
		return n->get_entity_core();
	}
	if (auto *n = Object::cast_to<AmplitudeEvent3D>(p_node)) {
		return n->get_entity_core();
	}
	if (auto *n = Object::cast_to<AmplitudeEvent2D>(p_node)) {
		return n->get_entity_core();
	}
	return nullptr;
}

bool is_entity_node(Node *p_node) {
	return Object::cast_to<AmplitudeEntity3D>(p_node) != nullptr || Object::cast_to<AmplitudeEntity2D>(p_node) != nullptr;
}

/// Entity nodes: their own entity. Others: the ancestor entity node's, then the private entity of an emitter/event.
Resolution resolve_amplitude_entity(Node *p_node) {
	EntityCore *own = own_core(p_node);
	if (is_entity_node(p_node)) {
		if (own != nullptr && own->valid()) {
			return { &own->sdk(), true };
		}
		return {};
	}
	EntityCore *ancestor = find_ancestor_entity(p_node);
	if (ancestor != nullptr && ancestor->valid()) {
		return { &ancestor->sdk(), false };
	}
	if (own != nullptr && own->valid()) {
		return { &own->sdk(), true };
	}
	return {};
}

} // namespace

NodeEntityRegistry::Record *NodeEntityRegistry::find_by_node(uint64_t p_node_id) const {
	for (const std::unique_ptr<Record> &record : _records) {
		if (record->node_id == p_node_id) {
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

const am::Entity &NodeEntityRegistry::acquire(Node *p_node, Lease *p_out_lease) {
	Lease lease;
	const am::Entity &global = AmplitudeService::get().global_entity();
	if (p_node == nullptr || !AmplitudeService::get().is_running()) {
		if (p_out_lease != nullptr) {
			*p_out_lease = lease;
		}
		return global;
	}
	const Resolution resolved = resolve_amplitude_entity(p_node);
	if (resolved.entity != nullptr) {
		lease.owned_by_node = resolved.owned_by_node;
		if (p_out_lease != nullptr) {
			*p_out_lease = lease;
		}
		return *resolved.entity;
	}

	const uint64_t node_id = static_cast<uint64_t>(p_node->get_instance_id());
	Record *record = find_by_node(node_id);
	if (record == nullptr) {
		auto created = std::make_unique<Record>();
		created->node_id = node_id;
		created->entity_id = kIdBase | (++_counter);
		created->core.create(created->entity_id);
		if (!created->core.valid()) {
			// Pool exhausted (one error logged by the core): play without the node's position.
			if (p_out_lease != nullptr) {
				*p_out_lease = lease;
			}
			return global;
		}
		push_transform(p_node, created->core);
		record = created.get();
		_records.push_back(std::move(created));
	}
	record->refs++;
	lease.id = record->entity_id;
	lease.owned_by_node = true;
	if (p_out_lease != nullptr) {
		*p_out_lease = lease;
	}
	return record->core.sdk();
}

const am::Entity *NodeEntityRegistry::find(Node *p_node, bool *p_out_owned) const {
	if (p_node == nullptr) {
		return nullptr;
	}
	const Resolution resolved = resolve_amplitude_entity(p_node);
	if (resolved.entity != nullptr) {
		if (p_out_owned != nullptr) {
			*p_out_owned = resolved.owned_by_node;
		}
		return resolved.entity;
	}
	const Record *record = find_by_node(static_cast<uint64_t>(p_node->get_instance_id()));
	if (record != nullptr && record->core.valid()) {
		if (p_out_owned != nullptr) {
			*p_out_owned = true;
		}
		return &record->core.sdk();
	}
	return nullptr;
}

void NodeEntityRegistry::release(uint64_t p_entity_id) {
	const auto it = std::find_if(_records.begin(), _records.end(),
								 [p_entity_id](const std::unique_ptr<Record> &p_record) { return p_record->entity_id == p_entity_id; });
	if (it == _records.end()) {
		return;
	}
	if (--(*it)->refs <= 0) {
		(*it)->core.release_deferred();
		_records.erase(it);
	}
}

void NodeEntityRegistry::tick() {
	for (size_t i = 0; i < _records.size();) {
		Record &record = *_records[i];
		Node *node = Object::cast_to<Node>(ObjectDB::get_instance(record.node_id));
		if (node == nullptr || !node->is_inside_tree()) {
			// An SDK event instance cannot outlive the entity it runs on.
			if (record.core.valid() && amEngine != nullptr) {
				amEngine->CancelEvents(record.core.sdk());
			}
			record.core.release_deferred();
			_records.erase(_records.begin() + static_cast<std::ptrdiff_t>(i));
			continue;
		}
		push_transform(node, record.core);
		++i;
	}
}

void NodeEntityRegistry::release_all() {
	for (const std::unique_ptr<Record> &record : _records) {
		record->core.release();
	}
	_records.clear();
}

} // namespace godot
