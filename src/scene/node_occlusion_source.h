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

#include "spatial/occlusion_processor.h"

#include <godot_cpp/classes/node.hpp>

#include <cstdint>

namespace godot {

/// An occlusion source that lives in the scene: the physics caster needs its node (for the world, the dimension
/// and the colliders to ignore) and its obstruction mask.
class NodeOcclusionSource : public amplitude_godot::spatial::OcclusionSource {
public:
	/// The node the source follows, or nullptr when it has none (such a source is never castable).
	virtual Node *occlusion_node() const = 0;
	virtual uint32_t obstruction_mask() const = 0;
};

} // namespace godot
