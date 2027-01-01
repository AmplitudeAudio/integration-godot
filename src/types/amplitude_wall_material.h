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

#include "spatial/absorption.h"

#include <godot_cpp/classes/resource.hpp>
#include <godot_cpp/variant/packed_float32_array.hpp>

namespace godot {

/// How a custom wall of an AmplitudeRoom absorbs sound. Can be shared by several walls and rooms: they follow its edits.
class AmplitudeWallMaterial : public Resource {
	GDCLASS(AmplitudeWallMaterial, Resource);

	amplitude_godot::spatial::AbsorptionBands _absorption;

protected:
	static void _bind_methods();

public:
	/// Starts as the SDK's gypsum board, the default of every wall.
	AmplitudeWallMaterial();

	/// Nine values, clamped to 0..1. Any other count is one error and changes nothing.
	void set_absorption(const PackedFloat32Array &p_absorption);
	PackedFloat32Array get_absorption() const;

	const amplitude_godot::spatial::AbsorptionBands &bands() const { return _absorption; }
};

} // namespace godot
