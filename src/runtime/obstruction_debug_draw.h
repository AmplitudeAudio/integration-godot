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

#include <godot_cpp/classes/viewport.hpp>
#include <godot_cpp/core/object.hpp>
#include <godot_cpp/variant/rid.hpp>

#include <vector>

namespace godot {

/// Draws the rays the occlusion processor cast each tick: green to red by amount, indirect rays at half alpha.
/// 3D: an ImmediateMesh on a MeshInstance3D; 2D: a Node2D overlay drawn through the canvas item API. The node lives
/// in the default listener's viewport and is created only while this object exists. Main thread only.
class ObstructionDebugDraw {
public:
	~ObstructionDebugDraw() { release(); }

	/// Starts a tick: forgets the rays of the previous one.
	void begin_frame() { _rays.clear(); }
	/// Called by the occlusion observer.
	void add(const amplitude_godot::spatial::RayCast &p_ray) { _rays.push_back(p_ray); }
	/// Clears the node and redraws the collected rays in p_viewport (nullptr = no listener: just clear).
	void end_frame(Viewport *p_viewport, bool p_2d, float p_units_per_meter);
	/// Frees the node, if it is still alive.
	void release();

private:
	void ensure_node(Viewport *p_viewport, bool p_2d);
	void draw_3d(float p_units_per_meter);
	void draw_2d(float p_units_per_meter);

	std::vector<amplitude_godot::spatial::RayCast> _rays;
	uint64_t _node_id = 0;
	uint64_t _viewport_id = 0;
	bool _is_2d = false;
};

} // namespace godot
