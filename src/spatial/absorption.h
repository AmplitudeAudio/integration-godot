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

#include <array>
#include <cstddef>

namespace amplitude_godot::spatial {

/// Absorption coefficients of a wall, one per octave band, from 0 (reflects everything) to 1 (absorbs everything).
using AbsorptionBands = std::array<float, 9>;

/// Copies `count` values into `out`, each clamped to 0..1 (the SDK takes the square root of 1 - absorption); NaN gives 0.
/// Returns false, and leaves `out` untouched, unless there are exactly nine values.
bool sanitize_absorption(const float *values, std::size_t count, AbsorptionBands &out);

} // namespace amplitude_godot::spatial
