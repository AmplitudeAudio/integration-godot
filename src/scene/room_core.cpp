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

#include "scene/room_core.h"

#include "runtime/amplitude_service.h"
#include "runtime/coordinates.h"
#include "runtime/spatial_runtime.h"

#include <godot_cpp/variant/utility_functions.hpp>

#include <algorithm>
#include <cmath>

namespace godot {

using namespace SparkyStudios::Audio::Amplitude;

RoomCore::RoomCore() {
	m_walls.fill(kDefaultWallMaterial);
}

RoomCore::~RoomCore() {
	stop();
}

void RoomCore::start(uint64_t p_id) {
	if (m_id != 0 || amEngine == nullptr) {
		return;
	}
	m_room = amEngine->AddRoom(static_cast<AmRoomID>(p_id));
	if (!m_room.Valid()) {
		m_room = Room();
		UtilityFunctions::push_error("[Amplitude] could not create room: increase game.rooms in the engine config");
		return;
	}
	m_id = p_id;
}

void RoomCore::stop() {
	if (m_id == 0) {
		return;
	}
	const uint64_t id = m_id;
	m_id = 0;
	SpatialRuntime &spatial = amplitude_godot::AmplitudeService::get().spatial();
	spatial.world().remove_room(id);
	// Entities that were in this room must re-apply it if the same id comes back as another SDK room state.
	spatial.targets().invalidate_room(id);
	if (amEngine != nullptr) {
		amEngine->RemoveRoom(static_cast<AmRoomID>(id));
	}
	m_room = Room();
}

void RoomCore::push(const amplitude_godot::spatial::OrientedBox &p_box, const AmVector3 &p_sdk_location, const SparkyStudios::Audio::Amplitude::Orientation &p_sdk_orientation, const AmVector3 &p_sdk_dimensions) {
	if (m_id == 0) {
		return;
	}
	amplitude_godot::AmplitudeService::get().spatial().world().set_room(m_id, p_box);
	m_room.SetLocation(p_sdk_location);
	m_room.SetOrientation(p_sdk_orientation);
	m_room.SetDimensions(p_sdk_dimensions);
	m_room.SetGain(m_gain);
	const auto material = [this](Wall p_wall) { return RoomWallMaterial(static_cast<eRoomWallMaterialType>(m_walls[p_wall])); };
	m_room.SetWallMaterials(material(LEFT), material(RIGHT), material(FLOOR), material(CEILING), material(FRONT), material(BACK));
	m_room.Update();
}

void RoomCore::set_gain(float p_gain) {
	m_gain = std::clamp(p_gain, 0.0f, 1.0f);
}

bool RoomCore::set_wall(Wall p_wall, int p_material) {
	if (p_material < 0 || p_material >= kWallMaterialCount) {
		UtilityFunctions::push_error("[Amplitude] invalid wall material: use one of the AmplitudeRoom WALL_MATERIAL_* values");
		return false;
	}
	m_walls[p_wall] = p_material;
	return true;
}

AmVector3 to_am_dimensions(float p_width, float p_height, float p_length, float p_units_per_meter) {
	AmVector3 d = amplitude_godot::to_am_position(p_width, p_height, p_length, p_units_per_meter);
	return { std::fabs(d[0]), std::fabs(d[1]), std::fabs(d[2]) };
}

} // namespace godot
