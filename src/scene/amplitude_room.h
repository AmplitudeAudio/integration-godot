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

#include "runtime/amplitude_service.h"
#include "scene/editor_outline_2d.h"
#include "scene/room_core.h"
#include "types/amplitude_wall_material.h"

#include <godot_cpp/classes/node2d.hpp>
#include <godot_cpp/classes/node3d.hpp>
#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/variant/packed_float32_array.hpp>
#include <godot_cpp/variant/packed_string_array.hpp>
#include <godot_cpp/variant/vector2.hpp>
#include <godot_cpp/variant/vector3.hpp>

namespace godot {

// The wall and enum members are the same in both classes.
#define AMPLITUDE_ROOM_WALL_MATERIALS \
	enum WallMaterial { \
		WALL_MATERIAL_TRANSPARENT, \
		WALL_MATERIAL_ACOUSTIC_TILE, \
		WALL_MATERIAL_CARPET_ON_CONCRETE, \
		WALL_MATERIAL_HEAVY_DRAPES, \
		WALL_MATERIAL_GYPSUM_BOARD, \
		WALL_MATERIAL_CONCRETE_UNPAINTED, \
		WALL_MATERIAL_WOOD, \
		WALL_MATERIAL_BRICK_PAINTED, \
		WALL_MATERIAL_FOAM_PANEL, \
		WALL_MATERIAL_GLASS, \
		WALL_MATERIAL_PLASTER_SMOOTH, \
		WALL_MATERIAL_METAL, \
		WALL_MATERIAL_MARBLE, \
		WALL_MATERIAL_WATER_SURFACE, \
		WALL_MATERIAL_ICE_SURFACE, \
		WALL_MATERIAL_CUSTOM, \
	};

#define AMPLITUDE_ROOM_WALL_ACCESSORS(Prop) \
	void set_##Prop(WallMaterial material); \
	WallMaterial get_##Prop() const; \
	void set_##Prop##_custom(const Ref<AmplitudeWallMaterial> &material); \
	Ref<AmplitudeWallMaterial> get_##Prop##_custom() const;

#define AMPLITUDE_ROOM_COMMON_DECLS \
	RoomCore _core; \
	bool _registered = false; \
\
protected: \
	static void _bind_methods(); \
	void _validate_property(PropertyInfo &p_property) const; \
\
public: \
	AMPLITUDE_ROOM_WALL_MATERIALS \
	void _notification(int p_what); \
	void on_engine_started() override; \
	void on_engine_stopping() override; \
	void set_gain(float gain); \
	float get_gain() const; \
	AMPLITUDE_ROOM_WALL_ACCESSORS(left_wall) \
	AMPLITUDE_ROOM_WALL_ACCESSORS(right_wall) \
	AMPLITUDE_ROOM_WALL_ACCESSORS(floor) \
	AMPLITUDE_ROOM_WALL_ACCESSORS(ceiling) \
	AMPLITUDE_ROOM_WALL_ACCESSORS(front_wall) \
	AMPLITUDE_ROOM_WALL_ACCESSORS(back_wall) \
	bool is_valid() const { return _core.valid(); } \
	int64_t get_room_id() const { return static_cast<int64_t>(_core.id()); } \
	PackedStringArray _get_configuration_warnings() const override; \
	PackedFloat32Array get_wall_absorption_for_tests(int wall) const { return _core.sdk_absorption_for_tests(wall); } \
	void push(); \
\
private: \
	void _set_wall(RoomCore::Wall wall, int material); \
	void _set_custom(RoomCore::Wall wall, const Ref<AmplitudeWallMaterial> &material); \
\
public:

/// A box-shaped acoustic room in 3D. Entities inside it get the room (smallest containing room wins).
class AmplitudeRoom3D : public Node3D, public amplitude_godot::AmplitudeService::Client {
	GDCLASS(AmplitudeRoom3D, Node3D);

	Vector3 _size{ 4, 3, 4 };

	AMPLITUDE_ROOM_COMMON_DECLS

	void set_size(const Vector3 &size);
	Vector3 get_size() const;
};

/// A box-shaped acoustic room in 2D: size is (length along forward, width across), height runs along the depth axis.
class AmplitudeRoom2D : public Node2D, public amplitude_godot::AmplitudeService::Client {
	GDCLASS(AmplitudeRoom2D, Node2D);

	Vector2 _size{ 400, 400 };
	float _height = 300.0f;

	AMPLITUDE_ROOM_COMMON_DECLS

	void set_size(const Vector2 &size);
	Vector2 get_size() const;
	void set_height(float height);
	float get_height() const;

	AMPLITUDE_EDITOR_OUTLINE_2D_DECLS
};

} // namespace godot

VARIANT_ENUM_CAST(godot::AmplitudeRoom3D::WallMaterial);
VARIANT_ENUM_CAST(godot::AmplitudeRoom2D::WallMaterial);
