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

#include "core/amplitude_config.h"
#include "scene/node_occlusion_source.h"
#include "spatial/obstruction_surfaces.h"
#include "spatial/spatial_types.h"

#include <godot_cpp/classes/node.hpp>

namespace godot {

/// Casts the rays of the occlusion processor into the Godot physics worlds. Main thread only, stateless.
class PhysicsCaster {
public:
	/// Hits collected along one logical ray (the first hit is re-cast past, see cast()).
	static constexpr int kMaxHitsPerRay = 8;

	/// The combined obstruction amount (0..1) between from and to (spatial space, metres), or -1 when the source
	/// cannot be cast: it is not in the tree, it is neither a 2D nor a 3D node, or its dimension or world differs
	/// from the listener's. upm is the number of scene units per metre.
	float cast(NodeOcclusionSource &src, const amplitude_godot::spatial::Vec3 &from, const amplitude_godot::spatial::Vec3 &to, Node *listener,
			const amplitude_godot::ObstructionConfig &cfg, const amplitude_godot::spatial::ObstructionSurfaces &surfaces, float upm) const;
};

} // namespace godot
