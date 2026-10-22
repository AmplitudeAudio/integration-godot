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

#include "scene/amplitude_instance_generators.h"

#include "spatial/polyline_sampling.h"

#include <godot_cpp/classes/curve2d.hpp>
#include <godot_cpp/classes/curve3d.hpp>
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/path2d.hpp>
#include <godot_cpp/classes/path3d.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

#include <algorithm>
#include <vector>

using namespace godot;

namespace {

constexpr float kMinSpacing = 0.01f;
constexpr const char *kNotInPathWarning = "The parent is not a path: put this generator under a Path3D (or Path2D in 2D).";

bool in_editor() {
	return Engine::get_singleton()->is_editor_hint();
}

// The curve is sampled in the path's space, then taken into the generator's local space; 2D lifts (x, y) to (x, 0, y).
std::vector<amplitude_godot::spatial::Vec3> polyline_3d(const Curve3D &curve, int samples, const Transform3D &to_local) {
	std::vector<amplitude_godot::spatial::Vec3> out;
	const int points = curve.get_point_count();
	const auto push = [&](const Vector3 &p) {
		const Vector3 l = to_local.xform(p);
		out.push_back({ l.x, l.y, l.z });
	};
	for (int s = 0; s < points - 1; ++s) {
		for (int k = 0; k < samples; ++k) {
			push(curve.sample(s, static_cast<double>(k) / samples));
		}
	}
	push(curve.get_point_position(points - 1));
	return out;
}

std::vector<amplitude_godot::spatial::Vec3> polyline_2d(const Curve2D &curve, int samples, const Transform2D &to_local) {
	std::vector<amplitude_godot::spatial::Vec3> out;
	const int points = curve.get_point_count();
	const auto push = [&](const Vector2 &p) {
		const Vector2 l = to_local.xform(p);
		out.push_back({ l.x, 0.0f, l.y });
	};
	for (int s = 0; s < points - 1; ++s) {
		for (int k = 0; k < samples; ++k) {
			push(curve.sample(s, static_cast<double>(k) / samples));
		}
	}
	push(curve.get_point_position(points - 1));
	return out;
}

} // namespace

// The members every generator shares. `p_generate_body` is the generator's own generate() after the emitter check.
#define AMPLITUDE_INSTANCE_GENERATOR_DEFINE(Class, p_hint_type)                                                                   \
	void Class::_bind_methods() {                                                                                                 \
		ClassDB::bind_method(D_METHOD("set_emitter", "emitter"), &Class::set_emitter);                                            \
		ClassDB::bind_method(D_METHOD("get_emitter"), &Class::get_emitter);                                                       \
		ADD_PROPERTY(PropertyInfo(Variant::NODE_PATH, "emitter", PROPERTY_HINT_NODE_PATH_VALID_TYPES, p_hint_type), "set_emitter", "get_emitter"); \
		ClassDB::bind_method(D_METHOD("set_weight", "weight"), &Class::set_weight);                                               \
		ClassDB::bind_method(D_METHOD("get_weight"), &Class::get_weight);                                                         \
		ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "weight", PROPERTY_HINT_RANGE, "0,1,0.01"), "set_weight", "get_weight");        \
		ClassDB::bind_method(D_METHOD("set_generate_on_ready", "generate"), &Class::set_generate_on_ready);                       \
		ClassDB::bind_method(D_METHOD("get_generate_on_ready"), &Class::get_generate_on_ready);                                   \
		ADD_PROPERTY(PropertyInfo(Variant::BOOL, "generate_on_ready"), "set_generate_on_ready", "get_generate_on_ready");         \
		ClassDB::bind_method(D_METHOD("generate"), &Class::generate);                                                             \
		ClassDB::bind_method(D_METHOD("clear"), &Class::clear);                                                                   \
		ClassDB::bind_method(D_METHOD("get_generated_count"), &Class::get_generated_count);                                       \
		ClassDB::bind_method(D_METHOD("_get_configuration_warnings_for_tests"), &Class::_get_configuration_warnings);             \
		bind_extra();                                                                                                             \
	}                                                                                                                             \
	void Class::_notification(int p_what) {                                                                                       \
		switch (p_what) {                                                                                                         \
			case NOTIFICATION_READY: {                                                                                            \
				if (_generate_on_ready && !in_editor()) {                                                                         \
					generate();                                                                                                   \
				}                                                                                                                 \
			} break;                                                                                                              \
			case NOTIFICATION_EXIT_TREE: {                                                                                        \
				_generator.clear(true);                                                                                           \
			} break;                                                                                                              \
			case NOTIFICATION_PARENTED: {                                                                                         \
				update_configuration_warnings();                                                                                  \
			} break;                                                                                                              \
		}                                                                                                                         \
	}                                                                                                                             \
	void Class::set_emitter(const NodePath &emitter) {                                                                            \
		_emitter = emitter;                                                                                                       \
		update_configuration_warnings();                                                                                          \
	}                                                                                                                             \
	NodePath Class::get_emitter() const {                                                                                         \
		return _emitter;                                                                                                          \
	}                                                                                                                             \
	void Class::set_weight(float weight) {                                                                                        \
		_weight = std::clamp(weight, 0.0f, 1.0f);                                                                                 \
	}                                                                                                                             \
	float Class::get_weight() const {                                                                                             \
		return _weight;                                                                                                           \
	}                                                                                                                             \
	void Class::set_generate_on_ready(bool generate) {                                                                            \
		_generate_on_ready = generate;                                                                                            \
	}                                                                                                                             \
	bool Class::get_generate_on_ready() const {                                                                                   \
		return _generate_on_ready;                                                                                                \
	}                                                                                                                             \
	void Class::clear() {                                                                                                         \
		_generator.clear();                                                                                                       \
	}                                                                                                                             \
	int Class::get_generated_count() const {                                                                                      \
		return _generator.count();                                                                                                \
	}

#define AMPLITUDE_PATH_GENERATOR_DEFINE(Class)                                                                                    \
	void Class::set_spacing(float spacing) {                                                                                      \
		_spacing = std::max(spacing, kMinSpacing);                                                                                \
	}                                                                                                                             \
	float Class::get_spacing() const {                                                                                            \
		return _spacing;                                                                                                          \
	}                                                                                                                             \
	void Class::set_samples_per_segment(int samples) {                                                                            \
		_samples_per_segment = std::max(samples, 1);                                                                              \
	}                                                                                                                             \
	int Class::get_samples_per_segment() const {                                                                                  \
		return _samples_per_segment;                                                                                              \
	}                                                                                                                             \
	void Class::set_closed(bool closed) {                                                                                         \
		_closed = closed;                                                                                                         \
	}                                                                                                                             \
	bool Class::is_closed() const {                                                                                               \
		return _closed;                                                                                                           \
	}

#define AMPLITUDE_PATH_GENERATOR_BIND(Class, p_spacing_hint)                                                                      \
	ClassDB::bind_method(D_METHOD("set_spacing", "spacing"), &Class::set_spacing);                                                \
	ClassDB::bind_method(D_METHOD("get_spacing"), &Class::get_spacing);                                                           \
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "spacing", PROPERTY_HINT_RANGE, p_spacing_hint), "set_spacing", "get_spacing");     \
	ClassDB::bind_method(D_METHOD("set_samples_per_segment", "samples"), &Class::set_samples_per_segment);                        \
	ClassDB::bind_method(D_METHOD("get_samples_per_segment"), &Class::get_samples_per_segment);                                   \
	ADD_PROPERTY(PropertyInfo(Variant::INT, "samples_per_segment", PROPERTY_HINT_RANGE, "1,64,1,or_greater"), "set_samples_per_segment", "get_samples_per_segment"); \
	ClassDB::bind_method(D_METHOD("set_closed", "closed"), &Class::set_closed);                                                   \
	ClassDB::bind_method(D_METHOD("is_closed"), &Class::is_closed);                                                               \
	ADD_PROPERTY(PropertyInfo(Variant::BOOL, "closed"), "set_closed", "is_closed");

// ---- Point generators ----

#define bind_extra() \
	ClassDB::bind_method(D_METHOD("set_points", "points"), &AmplitudePointInstanceGenerator3D::set_points); \
	ClassDB::bind_method(D_METHOD("get_points"), &AmplitudePointInstanceGenerator3D::get_points);           \
	ADD_PROPERTY(PropertyInfo(Variant::PACKED_VECTOR3_ARRAY, "points"), "set_points", "get_points")
AMPLITUDE_INSTANCE_GENERATOR_DEFINE(AmplitudePointInstanceGenerator3D, "AmplitudeEmitter3D")
#undef bind_extra

#define bind_extra() \
	ClassDB::bind_method(D_METHOD("set_points", "points"), &AmplitudePointInstanceGenerator2D::set_points); \
	ClassDB::bind_method(D_METHOD("get_points"), &AmplitudePointInstanceGenerator2D::get_points);           \
	ADD_PROPERTY(PropertyInfo(Variant::PACKED_VECTOR2_ARRAY, "points"), "set_points", "get_points")
AMPLITUDE_INSTANCE_GENERATOR_DEFINE(AmplitudePointInstanceGenerator2D, "AmplitudeEmitter2D")
#undef bind_extra

PackedStringArray AmplitudePointInstanceGenerator3D::_get_configuration_warnings() const {
	PackedStringArray warnings;
	const String w = _generator.emitter_warning(_emitter);
	if (!w.is_empty()) {
		warnings.push_back(w);
	}
	return warnings;
}

PackedStringArray AmplitudePointInstanceGenerator2D::_get_configuration_warnings() const {
	PackedStringArray warnings;
	const String w = _generator.emitter_warning(_emitter);
	if (!w.is_empty()) {
		warnings.push_back(w);
	}
	return warnings;
}

void AmplitudePointInstanceGenerator3D::set_points(const PackedVector3Array &points) {
	_points = points;
}

PackedVector3Array AmplitudePointInstanceGenerator3D::get_points() const {
	return _points;
}

void AmplitudePointInstanceGenerator2D::set_points(const PackedVector2Array &points) {
	_points = points;
}

PackedVector2Array AmplitudePointInstanceGenerator2D::get_points() const {
	return _points;
}

void AmplitudePointInstanceGenerator3D::generate() {
	if (in_editor()) {
		return;
	}
	Node *emitter = _generator.begin_generation(_emitter);
	if (emitter == nullptr) {
		return;
	}
	for (int i = 0; i < _points.size(); ++i) {
		_generator.spawn(emitter, _points[i], _weight);
	}
}

void AmplitudePointInstanceGenerator2D::generate() {
	if (in_editor()) {
		return;
	}
	Node *emitter = _generator.begin_generation(_emitter);
	if (emitter == nullptr) {
		return;
	}
	for (int i = 0; i < _points.size(); ++i) {
		_generator.spawn(emitter, Vector3(_points[i].x, _points[i].y, 0.0f), _weight);
	}
}

// ---- Path generators ----

#define bind_extra() AMPLITUDE_PATH_GENERATOR_BIND(AmplitudePathInstanceGenerator3D, "0.01,100,0.01,or_greater")
AMPLITUDE_INSTANCE_GENERATOR_DEFINE(AmplitudePathInstanceGenerator3D, "AmplitudeEmitter3D")
#undef bind_extra
AMPLITUDE_PATH_GENERATOR_DEFINE(AmplitudePathInstanceGenerator3D)

#define bind_extra() AMPLITUDE_PATH_GENERATOR_BIND(AmplitudePathInstanceGenerator2D, "0.01,2000,0.01,or_greater")
AMPLITUDE_INSTANCE_GENERATOR_DEFINE(AmplitudePathInstanceGenerator2D, "AmplitudeEmitter2D")
#undef bind_extra
AMPLITUDE_PATH_GENERATOR_DEFINE(AmplitudePathInstanceGenerator2D)

PackedStringArray AmplitudePathInstanceGenerator3D::_get_configuration_warnings() const {
	PackedStringArray warnings;
	const String w = _generator.emitter_warning(_emitter);
	if (!w.is_empty()) {
		warnings.push_back(w);
	}
	if (Object::cast_to<Path3D>(get_parent()) == nullptr) {
		warnings.push_back(kNotInPathWarning);
	}
	return warnings;
}

PackedStringArray AmplitudePathInstanceGenerator2D::_get_configuration_warnings() const {
	PackedStringArray warnings;
	const String w = _generator.emitter_warning(_emitter);
	if (!w.is_empty()) {
		warnings.push_back(w);
	}
	if (Object::cast_to<Path2D>(get_parent()) == nullptr) {
		warnings.push_back(kNotInPathWarning);
	}
	return warnings;
}

void AmplitudePathInstanceGenerator3D::generate() {
	if (in_editor()) {
		return;
	}
	auto *path = Object::cast_to<Path3D>(get_parent());
	if (path == nullptr) {
		_generator.clear();
		UtilityFunctions::push_error("[Amplitude] AmplitudePathInstanceGenerator3D must be a child of a Path3D");
		return;
	}
	Node *emitter = _generator.begin_generation(_emitter);
	if (emitter == nullptr) {
		return;
	}
	const Ref<Curve3D> curve = path->get_curve();
	if (curve.is_null() || curve->get_point_count() < 2) {
		return;
	}
	const auto line = polyline_3d(**curve, _samples_per_segment, get_transform().affine_inverse());
	for (const auto &p : amplitude_godot::spatial::resample_by_arc_length(line, _spacing, _closed)) {
		_generator.spawn(emitter, Vector3(p.x, p.y, p.z), _weight);
	}
}

void AmplitudePathInstanceGenerator2D::generate() {
	if (in_editor()) {
		return;
	}
	auto *path = Object::cast_to<Path2D>(get_parent());
	if (path == nullptr) {
		_generator.clear();
		UtilityFunctions::push_error("[Amplitude] AmplitudePathInstanceGenerator2D must be a child of a Path2D");
		return;
	}
	Node *emitter = _generator.begin_generation(_emitter);
	if (emitter == nullptr) {
		return;
	}
	const Ref<Curve2D> curve = path->get_curve();
	if (curve.is_null() || curve->get_point_count() < 2) {
		return;
	}
	const auto line = polyline_2d(**curve, _samples_per_segment, get_transform().affine_inverse());
	for (const auto &p : amplitude_godot::spatial::resample_by_arc_length(line, _spacing, _closed)) {
		_generator.spawn(emitter, Vector3(p.x, p.z, 0.0f), _weight);
	}
}
