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

#ifdef TOOLS_ENABLED

#include "core/amplitude_settings_keys.h"
#include "editor_model/shape_outlines.h"
#include "spatial/spatial_types.h"

#include <godot_cpp/classes/canvas_item.hpp>
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/classes/project_settings.hpp>
#include <godot_cpp/variant/color.hpp>
#include <godot_cpp/variant/packed_vector2_array.hpp>
#include <godot_cpp/variant/vector2.hpp>

#include <optional>
#include <vector>

/// Helpers of the editor-only outlines of the 2D nodes. The shapes come from editor_model in the 2D local frame; the
/// points are divided by the global scale because the runtime ignores node scale.
namespace amplitude_godot::editor_outline_2d {

inline const godot::Color kAttenuationInner(1, 1, 0);
inline const godot::Color kAttenuationOuter(1, 1, 0, 0.5f);
inline const godot::Color kRoom(0, 1, 1);
inline const godot::Color kEnvironmentInner(1, 0.65f, 0);
inline const godot::Color kEnvironmentBlend(1, 0.65f, 0, 0.5f);
inline const godot::Color kInstanceSphere(0, 1, 1);
inline const godot::Color kInstanceForward(0, 0, 1);

inline constexpr float kInstanceRadius = 0.2f;
inline constexpr float kInstanceForwardLength = 0.5f;

struct Layer {
	godot::Color color;
	std::vector<editor_model::Segment2> segments;
};

using Layers = std::vector<Layer>;

inline float units_per_meter() {
	godot::ProjectSettings *settings = godot::ProjectSettings::get_singleton();
	if (settings == nullptr) {
		return 1.0f;
	}
	const float upm = static_cast<float>(static_cast<double>(settings->get_setting(settings_keys::kUnitsPerMeter, 1.0)));
	return upm > 0.0f ? upm : 1.0f;
}

inline void add_layer(Layers &r_layers, const godot::Color &p_color, std::vector<editor_model::Segment2> p_segments) {
	if (!p_segments.empty()) {
		r_layers.push_back({ p_color, std::move(p_segments) });
	}
}

/// Divides every point by p_scale. A zero scale component gives nothing to draw.
inline Layers unscaled(const Layers &p_layers, const godot::Vector2 &p_scale) {
	if (p_scale.x == 0.0f || p_scale.y == 0.0f) {
		return {};
	}
	const spatial::Vec3 scale(p_scale.x, p_scale.y, 1.0f);
	const auto fix = [&scale](const spatial::Vec2 &p_point) {
		const spatial::Vec3 v = editor_model::unscale(spatial::Vec3(p_point.x, p_point.y, 1.0f), scale);
		return spatial::Vec2{ v.x, v.y };
	};
	Layers result;
	for (const Layer &layer : p_layers) {
		Layer out{ layer.color, {} };
		out.segments.reserve(layer.segments.size());
		for (const editor_model::Segment2 &s : layer.segments) {
			out.segments.push_back({ fix(s.a), fix(s.b) });
		}
		result.push_back(std::move(out));
	}
	return result;
}

/// Segment endpoints in pairs.
inline godot::PackedVector2Array flatten(const Layers &p_layers) {
	godot::PackedVector2Array points;
	for (const Layer &layer : p_layers) {
		for (const editor_model::Segment2 &s : layer.segments) {
			points.push_back(godot::Vector2(s.a.x, s.a.y));
			points.push_back(godot::Vector2(s.b.x, s.b.y));
		}
	}
	return points;
}

inline void draw(godot::CanvasItem *p_item, const Layers &p_layers) {
	for (const Layer &layer : p_layers) {
		for (const editor_model::Segment2 &s : layer.segments) {
			p_item->draw_line(godot::Vector2(s.a.x, s.a.y), godot::Vector2(s.b.x, s.b.y), layer.color);
		}
	}
}

} // namespace amplitude_godot::editor_outline_2d

// The members every outlined 2D node gets: _editor_layers() is defined per class, the rest by the IMPL macro.
#define AMPLITUDE_EDITOR_OUTLINE_2D_DECLS \
private: \
	bool _editor_selected = false; \
\
public: \
	void _draw() override; \
	void _set_editor_selected(bool p_selected); \
	godot::PackedVector2Array _get_editor_outline_for_tests() const; \
	amplitude_godot::editor_outline_2d::Layers _editor_layers() const;

#define AMPLITUDE_EDITOR_OUTLINE_2D_IMPL(Class) \
	void Class::_draw() { \
		if (!godot::Engine::get_singleton()->is_editor_hint() || !_editor_selected) { \
			return; \
		} \
		amplitude_godot::editor_outline_2d::draw(this, amplitude_godot::editor_outline_2d::unscaled(_editor_layers(), get_global_scale())); \
	} \
	void Class::_set_editor_selected(bool p_selected) { \
		_editor_selected = p_selected; \
		queue_redraw(); \
	} \
	godot::PackedVector2Array Class::_get_editor_outline_for_tests() const { \
		return amplitude_godot::editor_outline_2d::flatten(amplitude_godot::editor_outline_2d::unscaled(_editor_layers(), get_global_scale())); \
	}

#define AMPLITUDE_EDITOR_OUTLINE_2D_BIND(Class) \
	godot::ClassDB::bind_method(godot::D_METHOD("_set_editor_selected", "selected"), &Class::_set_editor_selected); \
	godot::ClassDB::bind_method(godot::D_METHOD("_get_editor_outline_for_tests"), &Class::_get_editor_outline_for_tests);

/// Redraws the selected outline after a transform change: the points are divided by the global scale.
#define AMPLITUDE_EDITOR_OUTLINE_2D_TRANSFORM_REDRAW() \
	if (godot::Engine::get_singleton()->is_editor_hint() && _editor_selected) { \
		queue_redraw(); \
	}

/// Redraws the outline after a shape change (the editor only).
#define AMPLITUDE_EDITOR_OUTLINE_2D_REDRAW() \
	if (godot::Engine::get_singleton()->is_editor_hint()) { \
		queue_redraw(); \
	}

#else

#define AMPLITUDE_EDITOR_OUTLINE_2D_DECLS
#define AMPLITUDE_EDITOR_OUTLINE_2D_IMPL(Class)
#define AMPLITUDE_EDITOR_OUTLINE_2D_BIND(Class)
#define AMPLITUDE_EDITOR_OUTLINE_2D_REDRAW()
#define AMPLITUDE_EDITOR_OUTLINE_2D_TRANSFORM_REDRAW()

#endif // TOOLS_ENABLED
