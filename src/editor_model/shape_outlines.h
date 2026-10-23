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

#include <optional>
#include <vector>

#include "editor_model/project_index.h"
#include "spatial/spatial_math.h"
#include "spatial/spatial_types.h"

namespace amplitude_godot::editor_model {

struct Segment3 {
	spatial::Vec3 a, b;
};

struct Segment2 {
	spatial::Vec2 a, b;
};

inline constexpr int kCircleSegments = 24;

/// Line segments outlining the shape in world space. Any required extent <= 0 gives no segments.
std::vector<Segment3> outline_3d(const spatial::ZoneShape &p_shape);

/// Footprint on the 2D plane: spatial (x, y, z) maps to (x, z).
std::vector<Segment2> outline_2d(const spatial::ZoneShape &p_shape);

/// The inner or outer zone of an attenuation shape, local (center 0, identity basis), in Godot units.
/// Returns nullopt when the shape has too few values.
std::optional<spatial::ZoneShape> attenuation_zone(const AttenuationShape &p_shape, bool p_outer, float p_units_per_meter);

/// The inner zone grown by p_blend. nullopt for cones or p_blend <= 0.
std::optional<spatial::ZoneShape> blend_shell(const spatial::ZoneShape &p_inner, float p_blend);

/// Component-wise divide. The caller skips drawing when a scale component is 0.
spatial::Vec3 unscale(const spatial::Vec3 &p_point, const spatial::Vec3 &p_scale);

} // namespace amplitude_godot::editor_model
