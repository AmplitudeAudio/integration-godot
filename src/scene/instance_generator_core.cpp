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

#include "scene/instance_generator_core.h"

#include "scene/amplitude_emitter.h"
#include "scene/amplitude_sound_instance.h"

#include <godot_cpp/core/object.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

#include <SparkyStudios/Audio/Amplitude/Core/Common/Constants.h>

namespace godot {

namespace {

Node *as_emitter(Node *node, bool is_3d) {
	if (is_3d) {
		return Object::cast_to<AmplitudeEmitter3D>(node);
	}
	return Object::cast_to<AmplitudeEmitter2D>(node);
}

void emitter_add(Node *emitter, Node *instance) {
	if (auto *e3 = Object::cast_to<AmplitudeEmitter3D>(emitter)) {
		e3->add_instance(instance);
	} else if (auto *e2 = Object::cast_to<AmplitudeEmitter2D>(emitter)) {
		e2->add_instance(instance);
	}
}

void emitter_remove(Node *emitter, Node *instance) {
	if (auto *e3 = Object::cast_to<AmplitudeEmitter3D>(emitter)) {
		e3->remove_instance(instance);
	} else if (auto *e2 = Object::cast_to<AmplitudeEmitter2D>(emitter)) {
		e2->remove_instance(instance);
	}
}

} // namespace

Node *InstanceGeneratorCore::find_emitter(const NodePath &path) const {
	if (path.is_empty() || !m_owner->is_inside_tree()) {
		return nullptr;
	}
	return as_emitter(m_owner->get_node_or_null(path), m_is_3d);
}

String InstanceGeneratorCore::emitter_warning(const NodePath &path) const {
	const char *expected = m_is_3d ? "AmplitudeEmitter3D" : "AmplitudeEmitter2D";
	if (path.is_empty()) {
		return String("No emitter is assigned: set 'emitter' to an ") + expected + ".";
	}
	if (!m_owner->is_inside_tree()) {
		return String();
	}
	Node *target = m_owner->get_node_or_null(path);
	if (target == nullptr) {
		return String("The emitter path does not resolve to a node: set 'emitter' to an ") + expected + ".";
	}
	if (as_emitter(target, m_is_3d) == nullptr) {
		return String("The emitter path points at a node that is not an ") + expected + ".";
	}
	return String();
}

Node *InstanceGeneratorCore::begin_generation(const NodePath &path) {
	clear();
	m_cap_warned = false;
	Node *emitter = find_emitter(path);
	if (emitter == nullptr) {
		const String warning = emitter_warning(path);
		UtilityFunctions::push_error("[Amplitude] Instance generator: ", warning.is_empty() ? String("the generator is not in the scene tree") : warning);
		return nullptr;
	}
	m_emitter_id = emitter->get_instance_id();
	return emitter;
}

void InstanceGeneratorCore::spawn(Node *emitter, const Vector3 &position, float weight) {
	// A channel holds at most kAmMaxChannelInstances instances: spawning more would only be refused by the engine.
	if (m_ids.size() >= static_cast<size_t>(SparkyStudios::Audio::Amplitude::kAmMaxChannelInstances)) {
		if (!m_cap_warned) {
			m_cap_warned = true;
			UtilityFunctions::push_warning("[Amplitude] Instance generator: a channel holds at most 1024 instances, the remaining instances are not generated (increase the spacing or shorten the path).");
		}
		return;
	}
	Node *instance = nullptr;
	if (m_is_3d) {
		auto *i3 = memnew(AmplitudeSoundInstance3D);
		i3->set_position(position);
		i3->set_weight(weight);
		instance = i3;
	} else {
		auto *i2 = memnew(AmplitudeSoundInstance2D);
		i2->set_position(Vector2(position.x, position.y));
		i2->set_weight(weight);
		instance = i2;
	}
	// No owner is set: the instance is runtime-only and never saved with the scene.
	m_owner->add_child(instance);
	m_ids.push_back(instance->get_instance_id());
	emitter_add(emitter, instance);
}

void InstanceGeneratorCore::clear(bool on_exit) {
	Node *emitter = m_emitter_id != 0 ? Object::cast_to<Node>(ObjectDB::get_instance(m_emitter_id)) : nullptr;
	for (const uint64_t id : m_ids) {
		Node *instance = Object::cast_to<Node>(ObjectDB::get_instance(id));
		if (instance == nullptr) {
			continue;
		}
		if (emitter != nullptr) {
			emitter_remove(emitter, instance);
		}
		if (!on_exit && instance->get_parent() == m_owner) {
			m_owner->remove_child(instance);
		}
		instance->queue_free();
	}
	m_ids.clear();
	m_emitter_id = 0;
}

int InstanceGeneratorCore::count() const {
	int live = 0;
	for (const uint64_t id : m_ids) {
		if (ObjectDB::get_instance(id) != nullptr) {
			++live;
		}
	}
	return live;
}

} // namespace godot
