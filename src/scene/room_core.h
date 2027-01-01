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

#include "spatial/spatial_math.h"
#include "types/amplitude_wall_material.h"

#include <godot_cpp/classes/ref.hpp>

#include <SparkyStudios/Audio/Amplitude/Amplitude.h>

#include <array>
#include <cstdint>

namespace godot {

/// The SDK Room of an AmplitudeRoom2D/3D node, and the part of the node logic the two share. Not a Godot class.
/// Main thread only. The room exists between start() and stop(); while it does not (engine stopped, pool full), every
/// call is a no-op.
class RoomCore {
public:
	/// Wall order, matching SparkyStudios::Audio::Amplitude::eRoomWall.
	enum Wall { LEFT,
		RIGHT,
		FLOOR,
		CEILING,
		FRONT,
		BACK,
		WALL_COUNT };

	static constexpr int kCustomWallMaterial = SparkyStudios::Audio::Amplitude::eRoomWallMaterialType_Custom;
	static constexpr int kWallMaterialCount = kCustomWallMaterial + 1;
	static constexpr int kDefaultWallMaterial = SparkyStudios::Audio::Amplitude::eRoomWallMaterialType_GypsumBoard;

	RoomCore();
	~RoomCore();
	RoomCore(const RoomCore &) = delete;
	RoomCore &operator=(const RoomCore &) = delete;

	/// AddRoom. Pushes one error when the room pool is exhausted; the core then stays inert.
	void start(uint64_t id);
	/// Leaves the spatial world, then RemoveRoom. Safe to call repeatedly.
	void stop();

	/// Registers the candidate in the spatial world, then pushes the SDK room state and updates it.
	void push(const amplitude_godot::spatial::OrientedBox &box, const SparkyStudios::Audio::Amplitude::AmVector3 &sdk_location,
			const SparkyStudios::Audio::Amplitude::Orientation &sdk_orientation, const SparkyStudios::Audio::Amplitude::AmVector3 &sdk_dimensions);

	bool valid() const { return m_id != 0; }
	uint64_t id() const { return m_id; }

	void set_gain(float gain);
	float gain() const { return m_gain; }
	/// False (and nothing changes) when the material is not in [0, kWallMaterialCount).
	bool set_wall(Wall wall, int material);
	int wall(Wall wall) const { return m_walls[wall]; }
	bool is_custom(Wall wall) const { return m_walls[wall] == kCustomWallMaterial; }
	/// Used while the wall is Custom. Null falls back to the default material.
	void set_custom_material(Wall wall, const Ref<AmplitudeWallMaterial> &material) { m_custom[wall] = material; }
	const Ref<AmplitudeWallMaterial> &custom_material(Wall wall) const { return m_custom[wall]; }

	/// The absorption the SDK room uses, read back from it. Empty while there is no SDK room.
	PackedFloat32Array sdk_absorption_for_tests(int wall) const;

private:
	SparkyStudios::Audio::Amplitude::Room m_room;
	/// 0 while there is no SDK room.
	uint64_t m_id = 0;
	SparkyStudios::Audio::Amplitude::RoomWallMaterial sdk_material(Wall wall) const;

	std::array<int, WALL_COUNT> m_walls;
	std::array<Ref<AmplitudeWallMaterial>, WALL_COUNT> m_custom;
	float m_gain = 1.0f;
};

/// Full dimensions in a room's local frame (width across, height up, length along forward), in scene units, as SDK
/// dimensions in metres: converted like a position, then made positive.
SparkyStudios::Audio::Amplitude::AmVector3 to_am_dimensions(float width, float height, float length, float units_per_meter);

} // namespace godot
