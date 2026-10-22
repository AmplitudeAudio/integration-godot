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

#include "runtime/spatial_runtime.h"

#include "scene/listener_core.h"
#include "scene/physics_caster.h"

#include <godot_cpp/classes/node2d.hpp>
#include <godot_cpp/classes/project_settings.hpp>
#include <godot_cpp/classes/viewport.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

#include <SparkyStudios/Audio/Amplitude/Amplitude.h>

namespace godot {

namespace {
bool setting_enabled(const char *p_name) {
	ProjectSettings *settings = ProjectSettings::get_singleton();
	return settings != nullptr && settings->has_setting(p_name) && static_cast<bool>(settings->get_setting(p_name));
}
} // namespace

void SpatialRuntime::on_engine_started(const amplitude_godot::AmplitudeConfig &p_config) {
	_obstruction = p_config.obstruction;
	_units_per_meter = p_config.units_per_meter;
	_surfaces.build(_obstruction.default_amount, _obstruction.material_amounts, _obstruction.group_amounts);
	_world.clear();
	_targets.clear();
	_sources.clear();
	_rooms_warned = false;
	_environments_warned = false;
	_debug_draw.reset();
	_sources.set_observer(nullptr);
	if (p_config.obstruction.debug_draw) {
		_debug_draw = std::make_unique<ObstructionDebugDraw>();
		_sources.set_observer([this](const amplitude_godot::spatial::RayCast &p_ray) { _debug_draw->add(p_ray); });
	}
	_tracking_rooms = amEngine != nullptr && amEngine->IsGameTrackingRooms();
	_tracking_environments = amEngine != nullptr && amEngine->IsGameTrackingEnvironmentAmounts();

	// Physics queries from _process read the direct space state, which is only safe while physics runs on the
	// main thread.
	if (setting_enabled("physics/3d/run_on_separate_thread") || setting_enabled("physics/2d/run_on_separate_thread")) {
		UtilityFunctions::push_warning("[Amplitude] physics/3d or physics/2d run_on_separate_thread is on: obstruction rays read a physics state that may be mid-update. Turn it off for reliable obstruction.");
	}
}

void SpatialRuntime::on_engine_stopping() {
	_sources.set_observer(nullptr);
	_debug_draw.reset();
	_targets.clear();
	_sources.clear();
	_world.clear();
	_tracking_rooms = false;
	_tracking_environments = false;
}

void SpatialRuntime::tick(double p_dt) {
	if (_world.dirty()) {
		_world.rebuild(_targets);
	}
	_targets.update(_tracking_rooms, _tracking_environments);

	// With no sources this only resets the ray count of the stats.
	const ListenerCore *listener = ListenerCore::default_core();
	Node *listener_node = listener != nullptr ? listener->owner() : nullptr;
	const bool has_listener = listener_node != nullptr && listener_node->is_inside_tree();
	const amplitude_godot::spatial::Vec3 listener_location = has_listener ? listener->spatial_location() : amplitude_godot::spatial::Vec3();
	const PhysicsCaster caster;
	if (_debug_draw) {
		_debug_draw->begin_frame();
	}
	_sources.update(has_listener ? &listener_location : nullptr, static_cast<float>(p_dt), _obstruction.occlusion,
			[&](amplitude_godot::spatial::OcclusionSource &p_source, const amplitude_godot::spatial::Vec3 &p_from, const amplitude_godot::spatial::Vec3 &p_to) {
				// Entity cores and sound instance cores register as sources, and they are all NodeOcclusionSources.
				return caster.cast(static_cast<NodeOcclusionSource &>(p_source), p_from, p_to, listener_node, _obstruction, _surfaces, _units_per_meter);
			});
	if (_debug_draw) {
		Viewport *viewport = has_listener ? listener_node->get_viewport() : nullptr;
		_debug_draw->end_frame(viewport, Object::cast_to<Node2D>(listener_node) != nullptr, _units_per_meter);
	}
}

void SpatialRuntime::warn_rooms_untracked_once() {
	if (_tracking_rooms || _rooms_warned) {
		return;
	}
	_rooms_warned = true;
	UtilityFunctions::push_warning("[Amplitude] the engine config has track_rooms = false: AmplitudeRoom nodes will not assign rooms to entities (the SDK will pick the largest containing room per sound instead). Set \"track_rooms\": true in the config's \"game\" section.");
}

void SpatialRuntime::warn_environments_untracked_once() {
	if (_tracking_environments || _environments_warned) {
		return;
	}
	_environments_warned = true;
	UtilityFunctions::push_warning("[Amplitude] the engine config has track_environments = false: AmplitudeEnvironment factors are computed by the SDK from the zones, and the plugin pushes none.");
}

Dictionary SpatialRuntime::stats() const {
	Dictionary d;
	d["rays_last_tick"] = _sources.last_ray_count();
	d["targets_updated_last_tick"] = static_cast<int64_t>(_targets.last_updated_count());
	d["targets"] = static_cast<int64_t>(_targets.target_count());
	d["sources"] = static_cast<int64_t>(_sources.source_count());
	d["rooms"] = static_cast<int64_t>(_world.room_count());
	d["environments"] = static_cast<int64_t>(_world.environment_count());
	return d;
}

} // namespace godot
