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

#include "spatial/spatial_types.h"

#include <vector>

namespace amplitude_godot::spatial {

// Resamples a polyline at equal arc-length spacing. Fewer than two points or a spacing <= 0 returns the input
// unchanged. A closed polyline wraps from the last point back to the first and does not repeat the first point.
std::vector<Vec3> resample_by_arc_length(const std::vector<Vec3> &p_polyline, float p_spacing, bool p_closed);

} // namespace amplitude_godot::spatial
