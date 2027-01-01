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

#include "scene/amplitude_room.h"

#include "runtime/coordinates_godot.h"
#include "runtime/spatial_runtime.h"
#include "scene/scene_transforms.h"
#include "scene/spatial_convert.h"

#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/callable_method_pointer.hpp>

#include <cmath>

using namespace godot;
using amplitude_godot::AmplitudeService;
namespace spatial = amplitude_godot::spatial;

namespace {
const char *const kWallMaterialHint = "Transparent,Acoustic Tile,Carpet On Concrete,Heavy Drapes,Gypsum Board,Concrete Unpainted,Wood,Brick Painted,Foam Panel,Glass,Plaster Smooth,Metal,Marble,Water Surface,Ice Surface,Custom";

struct WallProperty {
	RoomCore::Wall wall;
	const char *custom_property;
	const char *label;
};

constexpr WallProperty kWallProperties[] = {
	{ RoomCore::LEFT, "left_wall_custom", "left wall" },
	{ RoomCore::RIGHT, "right_wall_custom", "right wall" },
	{ RoomCore::FLOOR, "floor_custom", "floor" },
	{ RoomCore::CEILING, "ceiling_custom", "ceiling" },
	{ RoomCore::FRONT, "front_wall_custom", "front wall" },
	{ RoomCore::BACK, "back_wall_custom", "back wall" },
};

/// Keeps the material of a wall that is not Custom in the scene file, and out of the Inspector.
void hide_unused_custom(PropertyInfo &p_property, const RoomCore &p_core) {
	for (const WallProperty &property : kWallProperties) {
		if (p_property.name == StringName(property.custom_property) && !p_core.is_custom(property.wall)) {
			p_property.usage = PROPERTY_USAGE_NO_EDITOR;
		}
	}
}

PackedStringArray room_warnings(const RoomCore &p_core) {
	PackedStringArray warnings;
	for (const WallProperty &property : kWallProperties) {
		if (p_core.is_custom(property.wall) && p_core.custom_material(property.wall).is_null()) {
			warnings.push_back(String("The ") + property.label + " is Custom but has no material: it sounds like gypsum board. Set " + property.custom_property + ".");
		}
	}
	return warnings;
}

float half(float p_size, float p_units_per_meter) {
	return std::fabs(p_size) * 0.5f * spatial_scale(p_units_per_meter);
}

// The wall setters, getters and the gain share one shape in both classes.
#define AMPLITUDE_ROOM_WALL_IMPL(Class, Prop, Wall) \
	void Class::set_##Prop(WallMaterial p_material) { \
		_set_wall(RoomCore::Wall, p_material); \
	} \
	Class::WallMaterial Class::get_##Prop() const { \
		return static_cast<WallMaterial>(_core.wall(RoomCore::Wall)); \
	} \
	void Class::set_##Prop##_custom(const Ref<AmplitudeWallMaterial> &p_material) { \
		_set_custom(RoomCore::Wall, p_material); \
	} \
	Ref<AmplitudeWallMaterial> Class::get_##Prop##_custom() const { \
		return _core.custom_material(RoomCore::Wall); \
	}

#define AMPLITUDE_ROOM_COMMON_IMPL(Class) \
	void Class::_validate_property(PropertyInfo &p_property) const { \
		hide_unused_custom(p_property, _core); \
	} \
	PackedStringArray Class::_get_configuration_warnings() const { \
		return room_warnings(_core); \
	} \
	void Class::_set_wall(RoomCore::Wall p_wall, int p_material) { \
		const bool was_custom = _core.is_custom(p_wall); \
		if (!_core.set_wall(p_wall, p_material)) { \
			return; \
		} \
		push(); \
		if (_core.is_custom(p_wall) != was_custom) { \
			notify_property_list_changed(); \
			update_configuration_warnings(); \
		} \
	} \
	void Class::_set_custom(RoomCore::Wall p_wall, const Ref<AmplitudeWallMaterial> &p_material) { \
		/* Counted: one material can be on several walls of the room. By name: with Visual Studio, two callable_mp() of a */ \
		/* class with two bases may not compare equal. */ \
		const Callable on_changed(this, "_on_material_changed"); \
		if (const Ref<AmplitudeWallMaterial> old = _core.custom_material(p_wall); old.is_valid()) { \
			old->disconnect("changed", on_changed); \
		} \
		_core.set_custom_material(p_wall, p_material); \
		if (p_material.is_valid()) { \
			p_material->connect("changed", on_changed, CONNECT_REFERENCE_COUNTED); \
		} \
		push(); \
		update_configuration_warnings(); \
	} \
	void Class::set_gain(float p_gain) { \
		_core.set_gain(p_gain); \
		push(); \
	} \
	float Class::get_gain() const { \
		return _core.gain(); \
	} \
	AMPLITUDE_ROOM_WALL_IMPL(Class, left_wall, LEFT) \
	AMPLITUDE_ROOM_WALL_IMPL(Class, right_wall, RIGHT) \
	AMPLITUDE_ROOM_WALL_IMPL(Class, floor, FLOOR) \
	AMPLITUDE_ROOM_WALL_IMPL(Class, ceiling, CEILING) \
	AMPLITUDE_ROOM_WALL_IMPL(Class, front_wall, FRONT) \
	AMPLITUDE_ROOM_WALL_IMPL(Class, back_wall, BACK) \
	void Class::on_engine_started() { \
		_core.start(static_cast<uint64_t>(get_instance_id())); \
		if (_core.valid()) { \
			AmplitudeService::get().spatial().warn_rooms_untracked_once(); \
			push(); \
		} \
	} \
	void Class::on_engine_stopping() { \
		_core.stop(); \
	}

#define AMPLITUDE_ROOM_BIND_WALL(Class, Prop) \
	ClassDB::bind_method(D_METHOD("set_" #Prop, #Prop), &Class::set_##Prop); \
	ClassDB::bind_method(D_METHOD("get_" #Prop), &Class::get_##Prop); \
	ADD_PROPERTY(PropertyInfo(Variant::INT, #Prop, PROPERTY_HINT_ENUM, kWallMaterialHint), "set_" #Prop, "get_" #Prop); \
	ClassDB::bind_method(D_METHOD("set_" #Prop "_custom", "material"), &Class::set_##Prop##_custom); \
	ClassDB::bind_method(D_METHOD("get_" #Prop "_custom"), &Class::get_##Prop##_custom); \
	ADD_PROPERTY(PropertyInfo(Variant::OBJECT, #Prop "_custom", PROPERTY_HINT_RESOURCE_TYPE, "AmplitudeWallMaterial"), "set_" #Prop "_custom", "get_" #Prop "_custom");

#define AMPLITUDE_ROOM_BIND_COMMON(Class) \
	ClassDB::bind_method(D_METHOD("set_gain", "gain"), &Class::set_gain); \
	ClassDB::bind_method(D_METHOD("get_gain"), &Class::get_gain); \
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "gain", PROPERTY_HINT_RANGE, "0,1,0.01"), "set_gain", "get_gain"); \
	AMPLITUDE_ROOM_BIND_WALL(Class, left_wall) \
	AMPLITUDE_ROOM_BIND_WALL(Class, right_wall) \
	AMPLITUDE_ROOM_BIND_WALL(Class, floor) \
	AMPLITUDE_ROOM_BIND_WALL(Class, ceiling) \
	AMPLITUDE_ROOM_BIND_WALL(Class, front_wall) \
	AMPLITUDE_ROOM_BIND_WALL(Class, back_wall) \
	ClassDB::bind_method(D_METHOD("is_valid"), &Class::is_valid); \
	ClassDB::bind_method(D_METHOD("get_room_id"), &Class::get_room_id); \
	ClassDB::bind_method(D_METHOD("_on_material_changed"), &Class::push); \
	ClassDB::bind_method(D_METHOD("_get_configuration_warnings_for_tests"), &Class::_get_configuration_warnings); \
	ClassDB::bind_method(D_METHOD("_get_wall_absorption_for_tests", "wall"), &Class::get_wall_absorption_for_tests); \
	BIND_ENUM_CONSTANT(WALL_MATERIAL_TRANSPARENT); \
	BIND_ENUM_CONSTANT(WALL_MATERIAL_ACOUSTIC_TILE); \
	BIND_ENUM_CONSTANT(WALL_MATERIAL_CARPET_ON_CONCRETE); \
	BIND_ENUM_CONSTANT(WALL_MATERIAL_HEAVY_DRAPES); \
	BIND_ENUM_CONSTANT(WALL_MATERIAL_GYPSUM_BOARD); \
	BIND_ENUM_CONSTANT(WALL_MATERIAL_CONCRETE_UNPAINTED); \
	BIND_ENUM_CONSTANT(WALL_MATERIAL_WOOD); \
	BIND_ENUM_CONSTANT(WALL_MATERIAL_BRICK_PAINTED); \
	BIND_ENUM_CONSTANT(WALL_MATERIAL_FOAM_PANEL); \
	BIND_ENUM_CONSTANT(WALL_MATERIAL_GLASS); \
	BIND_ENUM_CONSTANT(WALL_MATERIAL_PLASTER_SMOOTH); \
	BIND_ENUM_CONSTANT(WALL_MATERIAL_METAL); \
	BIND_ENUM_CONSTANT(WALL_MATERIAL_MARBLE); \
	BIND_ENUM_CONSTANT(WALL_MATERIAL_WATER_SURFACE); \
	BIND_ENUM_CONSTANT(WALL_MATERIAL_ICE_SURFACE); \
	BIND_ENUM_CONSTANT(WALL_MATERIAL_CUSTOM);
} // namespace

// ---- 3D ----

void AmplitudeRoom3D::_bind_methods() {
	ClassDB::bind_method(D_METHOD("set_size", "size"), &AmplitudeRoom3D::set_size);
	ClassDB::bind_method(D_METHOD("get_size"), &AmplitudeRoom3D::get_size);
	ADD_PROPERTY(PropertyInfo(Variant::VECTOR3, "size", PROPERTY_HINT_NONE, "suffix:m"), "set_size", "get_size");
	AMPLITUDE_ROOM_BIND_COMMON(AmplitudeRoom3D)
}

void AmplitudeRoom3D::_notification(int p_what) {
	switch (p_what) {
		case NOTIFICATION_ENTER_TREE: {
			set_notify_transform(true);
			if (Engine::get_singleton()->is_editor_hint() || _registered) {
				return;
			}
			_registered = true;
			AmplitudeService::get().register_client(this);
		} break;
		case NOTIFICATION_EXIT_TREE: {
			if (!_registered) {
				return;
			}
			_registered = false;
			AmplitudeService::get().unregister_client(this);
			_core.stop();
		} break;
		case NOTIFICATION_TRANSFORM_CHANGED: {
			push();
			if (Engine::get_singleton()->is_editor_hint()) {
				update_gizmos();
			}
		} break;
	}
}

void AmplitudeRoom3D::push() {
	if (!_core.valid() || !is_inside_tree()) {
		return;
	}
	const float upm = amplitude_godot::scene_units_per_meter();
	const Transform3D xform = get_global_transform();
	spatial::OrientedBox box;
	box.center = to_spatial(xform.origin, upm);
	box.basis = basis_to_spatial(xform.basis);
	// Half extents in basis x, y, z: width, height, length (z is the depth along -forward).
	box.half_extents = { half(_size.x, upm), half(_size.y, upm), half(_size.z, upm) };
	_core.push(box, amplitude_godot::to_am_position(xform.origin, upm), amplitude_godot::to_am_orientation(xform.basis),
			to_am_dimensions(_size.x, _size.y, _size.z, upm));
}

void AmplitudeRoom3D::set_size(const Vector3 &p_size) {
	_size = p_size;
	push();
	if (Engine::get_singleton()->is_editor_hint()) {
		update_gizmos();
	}
}

Vector3 AmplitudeRoom3D::get_size() const {
	return _size;
}

AMPLITUDE_ROOM_COMMON_IMPL(AmplitudeRoom3D)

// ---- 2D ----

void AmplitudeRoom2D::_bind_methods() {
	ClassDB::bind_method(D_METHOD("set_size", "size"), &AmplitudeRoom2D::set_size);
	ClassDB::bind_method(D_METHOD("get_size"), &AmplitudeRoom2D::get_size);
	ADD_PROPERTY(PropertyInfo(Variant::VECTOR2, "size"), "set_size", "get_size");
	ClassDB::bind_method(D_METHOD("set_height", "height"), &AmplitudeRoom2D::set_height);
	ClassDB::bind_method(D_METHOD("get_height"), &AmplitudeRoom2D::get_height);
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "height", PROPERTY_HINT_RANGE, "0,10000,0.1,or_greater"), "set_height", "get_height");
	AMPLITUDE_ROOM_BIND_COMMON(AmplitudeRoom2D)
	AMPLITUDE_EDITOR_OUTLINE_2D_BIND(AmplitudeRoom2D)
}

void AmplitudeRoom2D::_notification(int p_what) {
	switch (p_what) {
		case NOTIFICATION_ENTER_TREE: {
			set_notify_transform(true);
			if (Engine::get_singleton()->is_editor_hint() || _registered) {
				return;
			}
			_registered = true;
			AmplitudeService::get().register_client(this);
		} break;
		case NOTIFICATION_EXIT_TREE: {
			if (!_registered) {
				return;
			}
			_registered = false;
			AmplitudeService::get().unregister_client(this);
			_core.stop();
		} break;
		case NOTIFICATION_TRANSFORM_CHANGED: {
			push();
			AMPLITUDE_EDITOR_OUTLINE_2D_TRANSFORM_REDRAW()
		} break;
	}
}

void AmplitudeRoom2D::push() {
	if (!_core.valid() || !is_inside_tree()) {
		return;
	}
	const float upm = amplitude_godot::scene_units_per_meter();
	const Transform2D xform = get_global_transform();
	Vector2 axis = xform.columns[0].normalized();
	if (axis.length_squared() == 0.0f) {
		axis = Vector2(1.0f, 0.0f); // zero scale: fall back to +X, like scene_orientation
	}
	spatial::OrientedBox box;
	box.center = to_spatial_2d(xform.columns[2], 0.0f, upm);
	box.basis = basis_to_spatial_2d(std::atan2(axis.y, axis.x));
	// size is (length along forward, width across): half extents (width, height, length) in basis x, y, z.
	box.half_extents = { half(_size.y, upm), half(_height, upm), half(_size.x, upm) };
	_core.push(box, amplitude_godot::scene_position(xform, 0.0f, upm), amplitude_godot::scene_orientation(xform),
			to_am_dimensions(_size.y, _height, _size.x, upm));
}

void AmplitudeRoom2D::set_size(const Vector2 &p_size) {
	_size = p_size;
	push();
	AMPLITUDE_EDITOR_OUTLINE_2D_REDRAW()
}

Vector2 AmplitudeRoom2D::get_size() const {
	return _size;
}

void AmplitudeRoom2D::set_height(float p_height) {
	_height = p_height;
	push();
	AMPLITUDE_EDITOR_OUTLINE_2D_REDRAW()
}

float AmplitudeRoom2D::get_height() const {
	return _height;
}

AMPLITUDE_ROOM_COMMON_IMPL(AmplitudeRoom2D)

#ifdef TOOLS_ENABLED
amplitude_godot::editor_outline_2d::Layers AmplitudeRoom2D::_editor_layers() const {
	namespace ol = amplitude_godot::editor_outline_2d;
	const Vector2 half = _size.abs() * 0.5f;
	ol::Layers layers;
	ol::add_layer(layers, ol::kRoom,
			amplitude_godot::editor_model::outline_2d(spatial::ZoneShape::box({}, basis_to_spatial_2d(0.0f), { half.y, std::fabs(_height) * 0.5f, half.x })));
	return layers;
}

AMPLITUDE_EDITOR_OUTLINE_2D_IMPL(AmplitudeRoom2D)
#endif
