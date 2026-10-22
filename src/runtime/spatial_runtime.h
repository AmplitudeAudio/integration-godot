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
#include "runtime/obstruction_debug_draw.h"
#include "spatial/obstruction_surfaces.h"
#include "spatial/occlusion_processor.h"
#include "spatial/spatial_processor.h"
#include "spatial/spatial_world.h"

#include <godot_cpp/variant/dictionary.hpp>

#include <memory>

namespace godot {

/// Runs the pure spatial processor inside the service tick. Owned by AmplitudeService. Main thread only.
/// It holds no SDK object: targets and rooms make their own SDK calls. After on_engine_stopping() it has no target
/// and no room left, so nothing calls into the SDK from here.
class SpatialRuntime {
public:
	/// Reads the tracking flags from the engine, builds the settings and resets the once-per-start warnings.
	void on_engine_started(const amplitude_godot::AmplitudeConfig &p_config);
	/// Forgets every target, room, environment and source.
	void on_engine_stopping();

	/// Rebuilds the world when it is dirty, updates the targets, then runs the occlusion update (rays are cast only
	/// while a default listener exists; without one every source smooths back to 0).
	void tick(double p_dt);

	amplitude_godot::spatial::SpatialWorld &world() { return _world; }
	amplitude_godot::spatial::SpatialProcessor &targets() { return _targets; }
	amplitude_godot::spatial::OcclusionProcessor &sources() { return _sources; }

	bool tracking_rooms() const { return _tracking_rooms; }
	bool tracking_environments() const { return _tracking_environments; }
	/// Once per engine start, when the engine config does not track the feature.
	void warn_rooms_untracked_once();
	void warn_environments_untracked_once();

	/// {rays_last_tick, targets_updated_last_tick, targets, sources, rooms, environments}
	Dictionary stats() const;

private:
	amplitude_godot::spatial::SpatialWorld _world;
	amplitude_godot::spatial::SpatialProcessor _targets;
	amplitude_godot::spatial::OcclusionProcessor _sources;
	amplitude_godot::ObstructionConfig _obstruction;
	amplitude_godot::spatial::ObstructionSurfaces _surfaces;
	std::unique_ptr<ObstructionDebugDraw> _debug_draw; // only while obstruction/debug_draw is on
	float _units_per_meter = 1.0f;
	bool _tracking_rooms = false;
	bool _tracking_environments = false;
	bool _rooms_warned = false;
	bool _environments_warned = false;
};

} // namespace godot
