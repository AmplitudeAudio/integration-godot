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

#include "scene/sound_instance_core.h"

#include "runtime/amplitude_service.h"
#include "runtime/spatial_runtime.h"
#include "scene/scene_transforms.h"
#include "scene/spatial_convert.h"

#include <godot_cpp/classes/node2d.hpp>
#include <godot_cpp/classes/node3d.hpp>

using namespace SparkyStudios::Audio::Amplitude;
using amplitude_godot::AmplitudeService;

namespace godot {

SoundInstanceCore::SoundInstanceCore(Node *owner) :
		m_node(owner) {}

SoundInstanceCore::~SoundInstanceCore() {
	// The owner is being destroyed: it must not be touched. The emitter's reconcile forgets its entry.
	unregister_source(false);
	unregister_target();
	if (m_bound) {
		const AmplitudeService &service = AmplitudeService::get();
		if (service.is_running() && service.session() == m_session && m_channel.Valid()) {
			m_channel.RemoveInstance(static_cast<AmChannelInstanceID>(m_id));
		}
		m_bound = false;
	}
}

bool SoundInstanceCore::live() const {
	const AmplitudeService &service = AmplitudeService::get();
	return m_bound && service.is_running() && service.session() == m_session && m_instance.Valid();
}

void SoundInstanceCore::update_location() {
	if (m_node == nullptr || !m_node->is_inside_tree()) {
		return;
	}
	const float upm = amplitude_godot::scene_units_per_meter();
	if (const Node3D *n3 = Object::cast_to<Node3D>(m_node)) {
		const Transform3D xform = n3->get_global_transform();
		m_target.set_location(to_spatial(xform.origin, upm));
		if (live()) {
			m_instance.SetLocation(amplitude_godot::scene_position(xform));
			if (m_track_orientation) {
				m_instance.SetOrientation(amplitude_godot::scene_orientation(xform));
			}
		}
	} else if (const Node2D *n2 = Object::cast_to<Node2D>(m_node)) {
		const Transform2D xform = n2->get_global_transform();
		m_target.set_location(to_spatial_2d(xform.columns[2], m_depth, upm));
		if (live()) {
			m_instance.SetLocation(amplitude_godot::scene_position(xform, m_depth, upm));
			if (m_track_orientation) {
				m_instance.SetOrientation(amplitude_godot::scene_orientation(xform));
			}
		}
	}
}

void SoundInstanceCore::push_transform() {
	if (m_bound) {
		update_location();
	}
}

void SoundInstanceCore::push_orientation() {
	if (!live()) {
		return;
	}
	if (m_track_orientation) {
		update_location();
	} else {
		m_instance.ResetOrientation();
	}
}

bool SoundInstanceCore::bind(const Channel &channel, void *owner_emitter, bool separate) {
	AmplitudeService &service = AmplitudeService::get();
	if (m_bound || !service.is_running() || !channel.Valid() || m_node == nullptr || !m_node->is_inside_tree()) {
		return false;
	}
	// The location is needed before the SDK call and before the target is registered.
	AmVector3 location = { 0.0f, 0.0f, 0.0f };
	const float upm = amplitude_godot::scene_units_per_meter();
	if (const Node3D *n3 = Object::cast_to<Node3D>(m_node)) {
		const Transform3D xform = n3->get_global_transform();
		m_target.set_location(to_spatial(xform.origin, upm));
		location = amplitude_godot::scene_position(xform);
	} else if (const Node2D *n2 = Object::cast_to<Node2D>(m_node)) {
		const Transform2D xform = n2->get_global_transform();
		m_target.set_location(to_spatial_2d(xform.columns[2], m_depth, upm));
		location = amplitude_godot::scene_position(xform, m_depth, upm);
	}
	const ChannelInstance instance = channel.AddInstance(location);
	if (!instance.Valid()) {
		return false;
	}
	m_channel = channel;
	m_instance = instance;
	m_id = static_cast<uint64_t>(instance.GetId());
	m_session = service.session();
	m_owner_emitter = owner_emitter;
	m_separate = separate;
	m_bound = true;

	m_instance.SetWeight(m_weight);
	if (m_track_orientation) {
		update_location();
	} else {
		m_instance.ResetOrientation();
	}
	if (separate) {
		register_target();
	}
	register_source();
	m_node->set_process(true);
	return true;
}

void SoundInstanceCore::unbind(bool remove_from_channel) {
	if (!m_bound) {
		return;
	}
	// Registered adapters are removed first: nothing may reach the instance afterwards.
	unregister_source(false);
	unregister_target();
	const AmplitudeService &service = AmplitudeService::get();
	if (remove_from_channel && service.is_running() && service.session() == m_session && m_channel.Valid()) {
		m_channel.RemoveInstance(static_cast<AmChannelInstanceID>(m_id));
	}
	m_instance.Clear();
	m_channel.Clear();
	m_owner_emitter = nullptr;
	m_bound = false;
	m_separate = false;
	m_id = 0;
	if (m_node != nullptr) {
		m_node->set_process(false);
	}
}

void SoundInstanceCore::set_weight(float weight) {
	m_weight = CLAMP(weight, 0.0f, 1.0f);
	if (live()) {
		m_instance.SetWeight(m_weight);
	}
}

void SoundInstanceCore::set_track_orientation(bool track) {
	m_track_orientation = track;
	push_orientation();
}

void SoundInstanceCore::set_obstruction(amplitude_godot::spatial::ObstructionMode mode, uint32_t mask) {
	m_mask = mask;
	if (mode == m_mode) {
		return;
	}
	m_mode = mode;
	// Mode None keeps the source registered: the processor treats it as ineligible and smooths its values back to 0.
	// Registration ends in unbind and the destructor.
	if (mode != amplitude_godot::spatial::ObstructionMode::None) {
		register_source();
	}
}

void SoundInstanceCore::register_source() {
	if (m_sources != nullptr || !m_bound || m_mode == amplitude_godot::spatial::ObstructionMode::None) {
		return;
	}
	m_sources = &AmplitudeService::get().spatial().sources();
	m_sources->add_source(&m_occlusion);
}

void SoundInstanceCore::unregister_source(bool write_zero) {
	if (m_sources == nullptr) {
		return;
	}
	m_sources->remove_source(&m_occlusion);
	m_sources = nullptr;
	if (write_zero) {
		m_occlusion.apply_occlusion(0.0f, 0.0f);
	}
}

void SoundInstanceCore::register_target() {
	if (m_targets != nullptr || !m_bound) {
		return;
	}
	m_targets = &AmplitudeService::get().spatial().targets();
	m_targets->add_target(&m_target);
}

void SoundInstanceCore::unregister_target() {
	if (m_targets != nullptr) {
		m_targets->remove_target(&m_target);
		m_targets = nullptr;
	}
}

void SoundInstanceCore::Target::apply_room(uint64_t room_id) {
	if (!m_core.live() || amEngine == nullptr) {
		return;
	}
	m_core.m_instance.SetRoom(room_id != 0 ? amEngine->GetRoom(static_cast<AmRoomID>(room_id)) : Room());
}

void SoundInstanceCore::OcclusionAdapter::apply_occlusion(float obstruction, float occlusion) {
	if (!m_core.live()) {
		return;
	}
	m_core.m_instance.SetObstruction(obstruction);
	m_core.m_instance.SetOcclusion(occlusion);
}

Dictionary SoundInstanceCore::spatial_state() const {
	Dictionary state;
	const bool is_live = live();
	state["bound"] = m_bound;
	state["instance_id"] = bound_id();
	state["weight"] = static_cast<double>(m_weight);
	state["room_id"] = static_cast<int64_t>(0);
	state["obstruction"] = 0.0;
	state["occlusion"] = 0.0;
	if (is_live) {
		const Room room = m_instance.GetRoom();
		state["weight"] = static_cast<double>(m_instance.GetWeight());
		state["room_id"] = static_cast<int64_t>(room.Valid() ? room.GetId() : 0);
		state["obstruction"] = static_cast<double>(m_instance.GetObstruction());
		state["occlusion"] = static_cast<double>(m_instance.GetOcclusion());
	}
	return state;
}

} // namespace godot
