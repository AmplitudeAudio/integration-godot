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
#include "scene/amplitude_environment.h"

#include "amplitude.h"
#include "runtime/coordinates_godot.h"
#include "runtime/spatial_runtime.h"
#include "scene/room_core.h"
#include "scene/scene_transforms.h"
#include "scene/spatial_convert.h"

#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/callable_method_pointer.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

#include <algorithm>
#include <cmath>

using namespace godot;
using amplitude_godot::AmplitudeService;
namespace spatial = amplitude_godot::spatial;

namespace {

/// Lengths never go below zero. A NaN is dropped to zero as well, so the zone math never sees one.
float clamp_length(float p_value) {
	return std::isnan(p_value) ? 0.0f : std::max(p_value, 0.0f);
}

Vector3 clamp_length(const Vector3 &p_value) {
	return Vector3(clamp_length(p_value.x), clamp_length(p_value.y), clamp_length(p_value.z));
}

Vector2 clamp_length(const Vector2 &p_value) {
	return Vector2(clamp_length(p_value.x), clamp_length(p_value.y));
}

float half(float p_size, float p_units_per_meter) {
	return p_size * 0.5f * spatial_scale(p_units_per_meter);
}

/// Hides the shape fields the current shape does not use. The names are shared by both classes, except the 2D box
/// height.
void hide_unused(PropertyInfo &p_property, int p_shape) {
	const StringName name = p_property.name;
	const bool box_field = name == StringName("size") || name == StringName("box_height");
	const bool radius_field = name == StringName("radius");
	const bool half_height_field = name == StringName("half_height");
	const bool cone_height_field = name == StringName("height");
	bool used = true;
	if (box_field) {
		used = p_shape == EnvironmentCore::BOX;
	} else if (radius_field) {
		used = p_shape != EnvironmentCore::BOX;
	} else if (half_height_field) {
		used = p_shape == EnvironmentCore::CAPSULE;
	} else if (cone_height_field) {
		used = p_shape == EnvironmentCore::CONE;
	}
	if (!used) {
		p_property.usage = PROPERTY_USAGE_NO_EDITOR;
	}
}

Dictionary spatial_state(const EnvironmentCore &p_core) {
	Dictionary state;
	state["valid"] = p_core.valid();
	state["environment_id"] = static_cast<int64_t>(p_core.id());
	state["effect_id"] = static_cast<int64_t>(p_core.applied_effect_id());
	return state;
}

/// Binds the properties both classes have, with the lengths' defaults in the range hints.
template <typename T>
void bind_shared(const char *p_length_hint) {
	ClassDB::bind_method(D_METHOD("set_shape", "shape"), &T::set_shape);
	ClassDB::bind_method(D_METHOD("get_shape"), &T::get_shape);
	ClassDB::add_property(T::get_class_static(), PropertyInfo(Variant::INT, "shape", PROPERTY_HINT_ENUM, "Box,Sphere,Capsule,Cone"), "set_shape", "get_shape");
	ClassDB::bind_method(D_METHOD("set_radius", "radius"), &T::set_radius);
	ClassDB::bind_method(D_METHOD("get_radius"), &T::get_radius);
	ClassDB::add_property(T::get_class_static(), PropertyInfo(Variant::FLOAT, "radius", PROPERTY_HINT_RANGE, p_length_hint), "set_radius", "get_radius");
	ClassDB::bind_method(D_METHOD("set_half_height", "half_height"), &T::set_half_height);
	ClassDB::bind_method(D_METHOD("get_half_height"), &T::get_half_height);
	ClassDB::add_property(T::get_class_static(), PropertyInfo(Variant::FLOAT, "half_height", PROPERTY_HINT_RANGE, p_length_hint), "set_half_height", "get_half_height");
	ClassDB::bind_method(D_METHOD("set_height", "height"), &T::set_height);
	ClassDB::bind_method(D_METHOD("get_height"), &T::get_height);
	ClassDB::add_property(T::get_class_static(), PropertyInfo(Variant::FLOAT, "height", PROPERTY_HINT_RANGE, p_length_hint), "set_height", "get_height");
	ClassDB::bind_method(D_METHOD("set_blend_distance", "blend_distance"), &T::set_blend_distance);
	ClassDB::bind_method(D_METHOD("get_blend_distance"), &T::get_blend_distance);
	ClassDB::add_property(T::get_class_static(), PropertyInfo(Variant::FLOAT, "blend_distance", PROPERTY_HINT_RANGE, p_length_hint), "set_blend_distance", "get_blend_distance");
	ClassDB::bind_method(D_METHOD("set_effect", "effect"), &T::set_effect);
	ClassDB::bind_method(D_METHOD("get_effect"), &T::get_effect);
	ClassDB::add_property(T::get_class_static(), PropertyInfo(Variant::OBJECT, "effect", PROPERTY_HINT_RESOURCE_TYPE, "AmplitudeEffectRef"), "set_effect", "get_effect");
	ClassDB::bind_method(D_METHOD("is_valid"), &T::is_valid);
	ClassDB::bind_method(D_METHOD("get_environment_id"), &T::get_environment_id);
	ClassDB::bind_method(D_METHOD("_on_bank_loaded", "file"), &T::_on_bank_loaded);
	ClassDB::bind_method(D_METHOD("_get_spatial_state_for_tests"), &T::get_spatial_state_for_tests);
}

/// Connects or disconnects the singleton's bank_loaded signal to the node's retry. The callable is by name: with Visual
/// Studio, a method pointer of a class with two bases has padding, and two callable_mp() of it may not compare equal.
void set_bank_signal(const Callable &p_callable, bool p_connected) {
	Amplitude *singleton = Amplitude::get_singleton();
	if (singleton == nullptr) {
		return;
	}
	const bool connected = singleton->is_connected("bank_loaded", p_callable);
	if (p_connected && !connected) {
		singleton->connect("bank_loaded", p_callable);
	} else if (!p_connected && connected) {
		singleton->disconnect("bank_loaded", p_callable);
	}
}

/// Applies the effect once, warning the first time it is not resolvable. Returns true when it must retry on a bank load.
bool apply_effect_or_wait(EnvironmentCore &p_core, bool &p_warned) {
	if (p_core.apply_effect()) {
		return false;
	}
	if (!p_warned) {
		p_warned = true;
		UtilityFunctions::push_warning(p_core.unresolved_effect_message());
	}
	return true;
}

} // namespace

// ---- 3D ----

AmplitudeEnvironment3D::AmplitudeEnvironment3D() {
	set_notify_transform(true);
}

void AmplitudeEnvironment3D::_bind_methods() {
	BIND_ENUM_CONSTANT(SHAPE_BOX);
	BIND_ENUM_CONSTANT(SHAPE_SPHERE);
	BIND_ENUM_CONSTANT(SHAPE_CAPSULE);
	BIND_ENUM_CONSTANT(SHAPE_CONE);
	bind_shared<AmplitudeEnvironment3D>("0,1000,0.01,or_greater,suffix:m");
	ClassDB::bind_method(D_METHOD("set_size", "size"), &AmplitudeEnvironment3D::set_size);
	ClassDB::bind_method(D_METHOD("get_size"), &AmplitudeEnvironment3D::get_size);
	ADD_PROPERTY(PropertyInfo(Variant::VECTOR3, "size", PROPERTY_HINT_NONE, "suffix:m"), "set_size", "get_size");
}

void AmplitudeEnvironment3D::_validate_property(PropertyInfo &p_property) const {
	hide_unused(p_property, _core.params().shape);
}

void AmplitudeEnvironment3D::_notification(int p_what) {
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
			_disconnect_bank_signal();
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

void AmplitudeEnvironment3D::on_engine_started() {
	_core.start(static_cast<uint64_t>(get_instance_id()));
	if (!_core.valid()) {
		return;
	}
	_effect_warned = false;
	AmplitudeService::get().spatial().warn_environments_untracked_once();
	push();
	_refresh_effect();
}

void AmplitudeEnvironment3D::on_engine_stopping() {
	_disconnect_bank_signal();
	_core.stop();
}

void AmplitudeEnvironment3D::_on_bank_loaded(const String &) {
	_refresh_effect();
}

void AmplitudeEnvironment3D::_refresh_effect() {
	if (!_core.valid()) {
		return;
	}
	set_bank_signal(Callable(this, "_on_bank_loaded"), apply_effect_or_wait(_core, _effect_warned));
}

void AmplitudeEnvironment3D::_disconnect_bank_signal() {
	set_bank_signal(Callable(this, "_on_bank_loaded"), false);
}

void AmplitudeEnvironment3D::push() {
	if (!_core.valid() || !is_inside_tree()) {
		return;
	}
	const float upm = amplitude_godot::scene_units_per_meter();
	const Transform3D xform = get_global_transform();
	EnvironmentCore::Frame frame(amplitude_godot::to_am_orientation(xform.basis));
	frame.units_per_meter = upm;
	frame.center = to_spatial(xform.origin, upm);
	frame.basis = basis_to_spatial(xform.basis);
	// Half extents in basis x, y, z: width, height, length (z is the depth along -forward).
	frame.box_half = { half(_size.x, upm), half(_size.y, upm), half(_size.z, upm) };
	frame.sdk_location = amplitude_godot::to_am_position(xform.origin, upm);
	frame.sdk_box_half = to_am_dimensions(_size.x * 0.5f, _size.y * 0.5f, _size.z * 0.5f, upm);
	_core.push(frame);
}

void AmplitudeEnvironment3D::set_shape(Shape p_shape) {
	if (p_shape < SHAPE_BOX || p_shape > SHAPE_CONE) {
		UtilityFunctions::push_error("[Amplitude] invalid environment shape: use one of the SHAPE_* values");
		return;
	}
	_core.params().shape = static_cast<int>(p_shape);
	notify_property_list_changed();
	push();
	if (Engine::get_singleton()->is_editor_hint()) {
		update_gizmos();
	}
}

AmplitudeEnvironment3D::Shape AmplitudeEnvironment3D::get_shape() const {
	return static_cast<Shape>(_core.params().shape);
}

void AmplitudeEnvironment3D::set_size(const Vector3 &p_size) {
	_size = clamp_length(p_size);
	push();
	if (Engine::get_singleton()->is_editor_hint()) {
		update_gizmos();
	}
}

Vector3 AmplitudeEnvironment3D::get_size() const {
	return _size;
}

void AmplitudeEnvironment3D::set_radius(float p_radius) {
	_core.params().radius = clamp_length(p_radius);
	push();
	if (Engine::get_singleton()->is_editor_hint()) {
		update_gizmos();
	}
}

float AmplitudeEnvironment3D::get_radius() const {
	return _core.params().radius;
}

void AmplitudeEnvironment3D::set_half_height(float p_half_height) {
	_core.params().half_height = clamp_length(p_half_height);
	push();
	if (Engine::get_singleton()->is_editor_hint()) {
		update_gizmos();
	}
}

float AmplitudeEnvironment3D::get_half_height() const {
	return _core.params().half_height;
}

void AmplitudeEnvironment3D::set_height(float p_height) {
	_core.params().cone_height = clamp_length(p_height);
	push();
	if (Engine::get_singleton()->is_editor_hint()) {
		update_gizmos();
	}
}

float AmplitudeEnvironment3D::get_height() const {
	return _core.params().cone_height;
}

void AmplitudeEnvironment3D::set_blend_distance(float p_blend) {
	_core.params().blend = clamp_length(p_blend);
	push();
	if (Engine::get_singleton()->is_editor_hint()) {
		update_gizmos();
	}
}

float AmplitudeEnvironment3D::get_blend_distance() const {
	return _core.params().blend;
}

void AmplitudeEnvironment3D::set_effect(const Ref<AmplitudeEffectRef> &p_effect) {
	_core.set_effect(p_effect);
	_refresh_effect();
}

Ref<AmplitudeEffectRef> AmplitudeEnvironment3D::get_effect() const {
	return _core.effect();
}

Dictionary AmplitudeEnvironment3D::get_spatial_state_for_tests() const {
	return spatial_state(_core);
}

// ---- 2D ----

AmplitudeEnvironment2D::AmplitudeEnvironment2D() {
	set_notify_transform(true);
}

void AmplitudeEnvironment2D::_bind_methods() {
	BIND_ENUM_CONSTANT(SHAPE_BOX);
	BIND_ENUM_CONSTANT(SHAPE_SPHERE);
	BIND_ENUM_CONSTANT(SHAPE_CAPSULE);
	BIND_ENUM_CONSTANT(SHAPE_CONE);
	bind_shared<AmplitudeEnvironment2D>("0,10000,0.1,or_greater");
	AMPLITUDE_EDITOR_OUTLINE_2D_BIND(AmplitudeEnvironment2D)
	ClassDB::bind_method(D_METHOD("set_size", "size"), &AmplitudeEnvironment2D::set_size);
	ClassDB::bind_method(D_METHOD("get_size"), &AmplitudeEnvironment2D::get_size);
	ADD_PROPERTY(PropertyInfo(Variant::VECTOR2, "size"), "set_size", "get_size");
	ClassDB::bind_method(D_METHOD("set_box_height", "box_height"), &AmplitudeEnvironment2D::set_box_height);
	ClassDB::bind_method(D_METHOD("get_box_height"), &AmplitudeEnvironment2D::get_box_height);
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "box_height", PROPERTY_HINT_RANGE, "0,10000,0.1,or_greater"), "set_box_height", "get_box_height");
}

void AmplitudeEnvironment2D::_validate_property(PropertyInfo &p_property) const {
	hide_unused(p_property, _core.params().shape);
}

void AmplitudeEnvironment2D::_notification(int p_what) {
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
			_disconnect_bank_signal();
			_core.stop();
		} break;
		case NOTIFICATION_TRANSFORM_CHANGED: {
			push();
			AMPLITUDE_EDITOR_OUTLINE_2D_TRANSFORM_REDRAW()
		} break;
	}
}

void AmplitudeEnvironment2D::on_engine_started() {
	_core.start(static_cast<uint64_t>(get_instance_id()));
	if (!_core.valid()) {
		return;
	}
	_effect_warned = false;
	AmplitudeService::get().spatial().warn_environments_untracked_once();
	push();
	_refresh_effect();
}

void AmplitudeEnvironment2D::on_engine_stopping() {
	_disconnect_bank_signal();
	_core.stop();
}

void AmplitudeEnvironment2D::_on_bank_loaded(const String &) {
	_refresh_effect();
}

void AmplitudeEnvironment2D::_refresh_effect() {
	if (!_core.valid()) {
		return;
	}
	set_bank_signal(Callable(this, "_on_bank_loaded"), apply_effect_or_wait(_core, _effect_warned));
}

void AmplitudeEnvironment2D::_disconnect_bank_signal() {
	set_bank_signal(Callable(this, "_on_bank_loaded"), false);
}

void AmplitudeEnvironment2D::push() {
	if (!_core.valid() || !is_inside_tree()) {
		return;
	}
	const float upm = amplitude_godot::scene_units_per_meter();
	const Transform2D xform = get_global_transform();
	Vector2 axis = xform.columns[0].normalized();
	if (axis.length_squared() == 0.0f) {
		axis = Vector2(1.0f, 0.0f); // zero scale: fall back to +X, like scene_orientation
	}
	EnvironmentCore::Frame frame(amplitude_godot::scene_orientation(xform));
	frame.units_per_meter = upm;
	frame.center = to_spatial_2d(xform.columns[2], 0.0f, upm);
	frame.basis = basis_to_spatial_2d(std::atan2(axis.y, axis.x));
	// size is (length along forward, width across): half extents (width, height, length) in basis x, y, z.
	frame.box_half = { half(_size.y, upm), half(_box_height, upm), half(_size.x, upm) };
	frame.sdk_location = amplitude_godot::scene_position(xform, 0.0f, upm);
	frame.sdk_box_half = to_am_dimensions(_size.y * 0.5f, _box_height * 0.5f, _size.x * 0.5f, upm);
	_core.push(frame);
}

void AmplitudeEnvironment2D::set_shape(Shape p_shape) {
	if (p_shape < SHAPE_BOX || p_shape > SHAPE_CONE) {
		UtilityFunctions::push_error("[Amplitude] invalid environment shape: use one of the SHAPE_* values");
		return;
	}
	_core.params().shape = static_cast<int>(p_shape);
	notify_property_list_changed();
	push();
	AMPLITUDE_EDITOR_OUTLINE_2D_REDRAW()
}

AmplitudeEnvironment2D::Shape AmplitudeEnvironment2D::get_shape() const {
	return static_cast<Shape>(_core.params().shape);
}

void AmplitudeEnvironment2D::set_size(const Vector2 &p_size) {
	_size = clamp_length(p_size);
	push();
	AMPLITUDE_EDITOR_OUTLINE_2D_REDRAW()
}

Vector2 AmplitudeEnvironment2D::get_size() const {
	return _size;
}

void AmplitudeEnvironment2D::set_box_height(float p_box_height) {
	_box_height = clamp_length(p_box_height);
	push();
	AMPLITUDE_EDITOR_OUTLINE_2D_REDRAW()
}

float AmplitudeEnvironment2D::get_box_height() const {
	return _box_height;
}

void AmplitudeEnvironment2D::set_radius(float p_radius) {
	_core.params().radius = clamp_length(p_radius);
	push();
	AMPLITUDE_EDITOR_OUTLINE_2D_REDRAW()
}

float AmplitudeEnvironment2D::get_radius() const {
	return _core.params().radius;
}

void AmplitudeEnvironment2D::set_half_height(float p_half_height) {
	_core.params().half_height = clamp_length(p_half_height);
	push();
	AMPLITUDE_EDITOR_OUTLINE_2D_REDRAW()
}

float AmplitudeEnvironment2D::get_half_height() const {
	return _core.params().half_height;
}

void AmplitudeEnvironment2D::set_height(float p_height) {
	_core.params().cone_height = clamp_length(p_height);
	push();
	AMPLITUDE_EDITOR_OUTLINE_2D_REDRAW()
}

float AmplitudeEnvironment2D::get_height() const {
	return _core.params().cone_height;
}

void AmplitudeEnvironment2D::set_blend_distance(float p_blend) {
	_core.params().blend = clamp_length(p_blend);
	push();
	AMPLITUDE_EDITOR_OUTLINE_2D_REDRAW()
}

float AmplitudeEnvironment2D::get_blend_distance() const {
	return _core.params().blend;
}

void AmplitudeEnvironment2D::set_effect(const Ref<AmplitudeEffectRef> &p_effect) {
	_core.set_effect(p_effect);
	_refresh_effect();
}

Ref<AmplitudeEffectRef> AmplitudeEnvironment2D::get_effect() const {
	return _core.effect();
}

Dictionary AmplitudeEnvironment2D::get_spatial_state_for_tests() const {
	return spatial_state(_core);
}

#ifdef TOOLS_ENABLED
amplitude_godot::editor_outline_2d::Layers AmplitudeEnvironment2D::_editor_layers() const {
	namespace ol = amplitude_godot::editor_outline_2d;
	namespace em = amplitude_godot::editor_model;
	// The same parameter mapping as EnvironmentCore: the node values are already in Godot units.
	const amplitude_godot::spatial::Mat3 basis = basis_to_spatial_2d(0.0f);
	const float radius = get_radius();
	spatial::ZoneShape inner;
	switch (get_shape()) {
		case SHAPE_SPHERE:
			inner = spatial::ZoneShape::sphere({}, radius);
			break;
		case SHAPE_CAPSULE:
			inner = spatial::ZoneShape::capsule({}, basis, radius, get_half_height());
			break;
		case SHAPE_CONE:
			inner = spatial::ZoneShape::cone({}, basis, radius, get_height());
			break;
		case SHAPE_BOX:
		default: {
			const Vector2 half = _size.abs() * 0.5f;
			inner = spatial::ZoneShape::box({}, basis, { half.y, std::fabs(_box_height) * 0.5f, half.x });
		} break;
	}
	ol::Layers layers;
	ol::add_layer(layers, ol::kEnvironmentInner, em::outline_2d(inner));
	if (const auto shell = em::blend_shell(inner, get_blend_distance())) {
		ol::add_layer(layers, ol::kEnvironmentBlend, em::outline_2d(*shell));
	}
	return layers;
}

AMPLITUDE_EDITOR_OUTLINE_2D_IMPL(AmplitudeEnvironment2D)
#endif
