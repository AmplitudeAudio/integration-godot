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

#include <SparkyStudios/Audio/Amplitude/Core/Common.h>
#include <SparkyStudios/Audio/Amplitude/Math/Orientation.h>

namespace amplitude_godot {

/// Converts a Godot position (right-handed, Y-up, -Z forward) to the SDK's
/// internal coordinate system, then divides by units_per_meter.
/// A units_per_meter value <= 0 is invalid and falls back to 1 (no scaling).
SparkyStudios::Audio::Amplitude::AmVector3 to_am_position(float x, float y, float z, float units_per_meter);

/// Inverse of to_am_position: converts an SDK position (meters) back to Godot coordinates,
/// multiplying by units_per_meter (<= 0 falls back to 1).
SparkyStudios::Audio::Amplitude::AmVector3 from_am_position(const SparkyStudios::Audio::Amplitude::AmVector3 &position, float units_per_meter);

/// Builds an SDK orientation from Godot forward (-basis.z) and up (basis.y) vectors.
SparkyStudios::Audio::Amplitude::Orientation to_am_orientation(const float forward[3], const float up[3]);

} // namespace amplitude_godot
