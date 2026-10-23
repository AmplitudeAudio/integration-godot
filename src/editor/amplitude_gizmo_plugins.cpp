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

#include "editor/amplitude_gizmo_plugins.h"

#include "core/amplitude_settings_keys.h"
#include "editor/amplitude_project_watcher.h"
#include "editor_model/shape_outlines.h"
#include "scene/amplitude_emitter.h"
#include "scene/amplitude_environment.h"
#include "scene/amplitude_room.h"
#include "scene/amplitude_sound_instance.h"

#include <godot_cpp/classes/editor_interface.hpp>
#include <godot_cpp/classes/editor_selection.hpp>
#include <godot_cpp/classes/project_settings.hpp>
#include <godot_cpp/classes/standard_material3d.hpp>
#include <godot_cpp/core/object.hpp>

#include <cmath>

using namespace godot;
namespace em = amplitude_godot::editor_model;
namespace spatial = amplitude_godot::spatial;

namespace amplitude_godot::editor {

namespace {
const Color kAttenuationInner(1, 1, 0);
const Color kAttenuationOuter(1, 1, 0, 0.5f);
const Color kRoom(0, 1, 1);
const Color kEnvironmentInner(1, 0.65f, 0);
const Color kEnvironmentBlend(1, 0.65f, 0, 0.5f);
const Color kInstanceSphere(0, 1, 1);
const Color kInstanceForward(0, 0, 1);

const float kInstanceRadius = 0.2f;
const float kInstanceForwardLength = 0.5f;
} // namespace

float AmplitudeGizmoPluginBase::units_per_meter() {
	ProjectSettings *settings = ProjectSettings::get_singleton();
	if (settings == nullptr) {
		return 1.0f;
	}
	const float upm = static_cast<float>(static_cast<double>(settings->get_setting(settings_keys::kUnitsPerMeter, 1.0)));
	return upm > 0.0f ? upm : 1.0f;
}

bool AmplitudeGizmoPluginBase::is_selected(Node3D *p_node) {
	EditorInterface *editor = EditorInterface::get_singleton();
	if (editor == nullptr || p_node == nullptr) {
		return false;
	}
	EditorSelection *selection = editor->get_selection();
	return selection != nullptr && selection->get_selected_nodes().has(p_node);
}

void AmplitudeGizmoPluginBase::draw_shape(const Ref<EditorNode3DGizmo> &p_gizmo, const spatial::ZoneShape &p_shape, const String &p_material) {
	Node3D *node = p_gizmo->get_node_3d();
	if (node == nullptr) {
		return;
	}
	const Vector3 scale = node->get_global_basis().get_scale().abs();
	if (scale.x == 0.0f || scale.y == 0.0f || scale.z == 0.0f) {
		return;
	}
	const spatial::Vec3 spatial_scale(scale.x, scale.y, scale.z);
	const std::vector<em::Segment3> segments = em::outline_3d(p_shape);
	if (segments.empty()) {
		return;
	}
	PackedVector3Array lines;
	lines.resize(static_cast<int64_t>(segments.size()) * 2);
	int64_t i = 0;
	for (const em::Segment3 &segment : segments) {
		const spatial::Vec3 a = em::unscale(segment.a, spatial_scale);
		const spatial::Vec3 b = em::unscale(segment.b, spatial_scale);
		lines.set(i++, Vector3(a.x, a.y, a.z));
		lines.set(i++, Vector3(b.x, b.y, b.z));
	}
	p_gizmo->add_lines(lines, get_material(p_material, p_gizmo));
}

// ---- Emitter ----

AmplitudeEmitterGizmoPlugin::AmplitudeEmitterGizmoPlugin() {
	create_material("inner", kAttenuationInner);
	create_material("outer", kAttenuationOuter);
}

bool AmplitudeEmitterGizmoPlugin::_has_gizmo(Node3D *p_for_node_3d) const {
	return Object::cast_to<AmplitudeEmitter3D>(p_for_node_3d) != nullptr;
}

String AmplitudeEmitterGizmoPlugin::_get_gizmo_name() const {
	return "AmplitudeEmitter3D";
}

void AmplitudeEmitterGizmoPlugin::_redraw(const Ref<EditorNode3DGizmo> &p_gizmo) {
	p_gizmo->clear();
	auto *emitter = Object::cast_to<AmplitudeEmitter3D>(p_gizmo->get_node_3d());
	if (emitter == nullptr || !is_selected(emitter)) {
		return;
	}
	const Ref<AmplitudeSoundObjectRef> sound = emitter->get_sound();
	AmplitudeProjectWatcher *watcher = AmplitudeProjectWatcher::get_singleton();
	if (sound.is_null() || sound->get_id() == 0 || watcher == nullptr) {
		return;
	}
	const auto attenuation = watcher->index().attenuation_for(static_cast<uint64_t>(sound->get_id()));
	if (!attenuation.has_value()) {
		return;
	}
	const float upm = units_per_meter();
	if (const auto inner = em::attenuation_zone(*attenuation, false, upm)) {
		draw_shape(p_gizmo, *inner, "inner");
	}
	if (const auto outer = em::attenuation_zone(*attenuation, true, upm)) {
		draw_shape(p_gizmo, *outer, "outer");
	}
}

// ---- Room ----

AmplitudeRoomGizmoPlugin::AmplitudeRoomGizmoPlugin() {
	create_material("room", kRoom);
}

bool AmplitudeRoomGizmoPlugin::_has_gizmo(Node3D *p_for_node_3d) const {
	return Object::cast_to<AmplitudeRoom3D>(p_for_node_3d) != nullptr;
}

String AmplitudeRoomGizmoPlugin::_get_gizmo_name() const {
	return "AmplitudeRoom3D";
}

void AmplitudeRoomGizmoPlugin::_redraw(const Ref<EditorNode3DGizmo> &p_gizmo) {
	p_gizmo->clear();
	auto *room = Object::cast_to<AmplitudeRoom3D>(p_gizmo->get_node_3d());
	if (room == nullptr || !is_selected(room)) {
		return;
	}
	const Vector3 half = room->get_size().abs() * 0.5f;
	draw_shape(p_gizmo, spatial::ZoneShape::box({}, {}, { half.x, half.y, half.z }), "room");
}

// ---- Environment ----

AmplitudeEnvironmentGizmoPlugin::AmplitudeEnvironmentGizmoPlugin() {
	create_material("inner", kEnvironmentInner);
	create_material("blend", kEnvironmentBlend);
}

bool AmplitudeEnvironmentGizmoPlugin::_has_gizmo(Node3D *p_for_node_3d) const {
	return Object::cast_to<AmplitudeEnvironment3D>(p_for_node_3d) != nullptr;
}

String AmplitudeEnvironmentGizmoPlugin::_get_gizmo_name() const {
	return "AmplitudeEnvironment3D";
}

void AmplitudeEnvironmentGizmoPlugin::_redraw(const Ref<EditorNode3DGizmo> &p_gizmo) {
	p_gizmo->clear();
	auto *environment = Object::cast_to<AmplitudeEnvironment3D>(p_gizmo->get_node_3d());
	if (environment == nullptr || !is_selected(environment)) {
		return;
	}
	// The same parameter mapping as EnvironmentCore: the node values are already in Godot units.
	const float radius = environment->get_radius();
	spatial::ZoneShape inner;
	switch (environment->get_shape()) {
		case AmplitudeEnvironment3D::SHAPE_SPHERE:
			inner = spatial::ZoneShape::sphere({}, radius);
			break;
		case AmplitudeEnvironment3D::SHAPE_CAPSULE:
			inner = spatial::ZoneShape::capsule({}, {}, radius, environment->get_half_height());
			break;
		case AmplitudeEnvironment3D::SHAPE_CONE:
			inner = spatial::ZoneShape::cone({}, {}, radius, environment->get_height());
			break;
		case AmplitudeEnvironment3D::SHAPE_BOX:
		default: {
			const Vector3 half = environment->get_size() * 0.5f;
			inner = spatial::ZoneShape::box({}, {}, { half.x, half.y, half.z });
		} break;
	}
	draw_shape(p_gizmo, inner, "inner");
	if (const auto shell = em::blend_shell(inner, environment->get_blend_distance())) {
		draw_shape(p_gizmo, *shell, "blend");
	}
}

// ---- Sound instance ----

AmplitudeSoundInstanceGizmoPlugin::AmplitudeSoundInstanceGizmoPlugin() {
	create_material("sphere", kInstanceSphere);
	create_material("forward", kInstanceForward);
}

bool AmplitudeSoundInstanceGizmoPlugin::_has_gizmo(Node3D *p_for_node_3d) const {
	return Object::cast_to<AmplitudeSoundInstance3D>(p_for_node_3d) != nullptr;
}

String AmplitudeSoundInstanceGizmoPlugin::_get_gizmo_name() const {
	return "AmplitudeSoundInstance3D";
}

void AmplitudeSoundInstanceGizmoPlugin::_redraw(const Ref<EditorNode3DGizmo> &p_gizmo) {
	p_gizmo->clear();
	Node3D *instance = p_gizmo->get_node_3d();
	if (instance == nullptr || !is_selected(instance)) {
		return;
	}
	const float upm = units_per_meter();
	draw_shape(p_gizmo, spatial::ZoneShape::sphere({}, kInstanceRadius * upm), "sphere");
	const Vector3 scale = instance->get_global_basis().get_scale().abs();
	if (scale.x == 0.0f || scale.y == 0.0f || scale.z == 0.0f) {
		return;
	}
	PackedVector3Array line;
	line.push_back(Vector3());
	line.push_back(Vector3(0.0f, 0.0f, -kInstanceForwardLength * upm / scale.z));
	p_gizmo->add_lines(line, get_material("forward", p_gizmo));
}

} // namespace amplitude_godot::editor
