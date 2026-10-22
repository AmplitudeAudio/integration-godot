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

#include "spatial/spatial_math.h"
#include "types/amplitude_refs.h"

#include <godot_cpp/classes/ref.hpp>

#include <SparkyStudios/Audio/Amplitude/Amplitude.h>

#include <cstdint>

namespace godot {

/// The SDK Environment of an AmplitudeEnvironment2D/3D node, and the part of the node logic the two share. Not a Godot
/// class. Main thread only. The environment exists between start() and stop(); while it does not (engine stopped, pool
/// full), every call is a no-op.
class EnvironmentCore {
public:
	/// Shape order, matching the Shape enum of both node classes.
	enum Shape { BOX,
		SPHERE,
		CAPSULE,
		CONE,
		SHAPE_COUNT };

	/// The shape lengths and the blend distance, in scene units, already clamped to >= 0 by the setters.
	struct Params {
		int shape = BOX;
		float radius = 0.0f;
		float half_height = 0.0f;
		float cone_height = 0.0f;
		float blend = 0.0f;
	};

	/// Where the zone is and how the box is sized, in spatial space (metres) and in the SDK's coordinates.
	struct Frame {
		amplitude_godot::spatial::Vec3 center;
		amplitude_godot::spatial::Mat3 basis;
		/// Half extents in basis x, y, z (spatial metres).
		amplitude_godot::spatial::Vec3 box_half;
		SparkyStudios::Audio::Amplitude::AmVector3 sdk_location;
		SparkyStudios::Audio::Amplitude::Orientation sdk_orientation;
		/// The same half extents as SDK dimensions in metres.
		SparkyStudios::Audio::Amplitude::AmVector3 sdk_box_half;
		float units_per_meter = 1.0f;

		explicit Frame(const SparkyStudios::Audio::Amplitude::Orientation &p_orientation) :
				sdk_orientation(p_orientation) {}
	};

	EnvironmentCore(float p_radius, float p_half_height, float p_cone_height, float p_blend);
	~EnvironmentCore();
	EnvironmentCore(const EnvironmentCore &) = delete;
	EnvironmentCore &operator=(const EnvironmentCore &) = delete;

	/// AddEnvironment. Pushes one error when the environment pool is exhausted; the core then stays inert.
	void start(uint64_t p_id);
	/// Leaves the spatial world, then RemoveEnvironment. Safe to call repeatedly.
	void stop();

	/// Registers the zone in the spatial world, then pushes the SDK zone, location and orientation.
	void push(const Frame &p_frame);

	bool valid() const { return m_id != 0; }
	uint64_t id() const { return m_id; }

	Params &params() { return m_params; }
	const Params &params() const { return m_params; }

	void set_effect(const Ref<AmplitudeEffectRef> &p_effect) { m_effect = p_effect; }
	Ref<AmplitudeEffectRef> effect() const { return m_effect; }
	/// Resolves the effect quietly and gives it to the SDK environment. An unset reference clears the SDK effect.
	/// False only when a reference is set but its effect is not in a loaded bank (yet).
	bool apply_effect();
	/// The id of the effect the SDK environment holds, 0 for none.
	uint64_t applied_effect_id() const { return m_effect_id; }
	/// "[Amplitude] effect ... is not in any loaded bank yet" text for the current reference.
	String unresolved_effect_message() const;

private:
	SparkyStudios::Audio::Amplitude::Environment m_environment;
	/// 0 while there is no SDK environment.
	uint64_t m_id = 0;
	Params m_params;
	Ref<AmplitudeEffectRef> m_effect;
	uint64_t m_effect_id = 0;
};

} // namespace godot
