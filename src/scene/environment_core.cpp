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
#include "scene/environment_core.h"

#include "runtime/amplitude_service.h"
#include "runtime/spatial_runtime.h"
#include "scene/spatial_convert.h"

#include <godot_cpp/variant/utility_functions.hpp>

#include <algorithm>
#include <memory>

namespace godot {

using namespace SparkyStudios::Audio::Amplitude;
namespace spatial = amplitude_godot::spatial;

namespace {

/// The SDK zone for the shape: the inner shape and the same shape grown by the blend distance. Lengths are metres.
std::shared_ptr<Zone> make_zone(const EnvironmentCore::Params &p_params, const EnvironmentCore::Frame &p_frame, float p_blend) {
	const float s = spatial_scale(p_frame.units_per_meter);
	const float radius = p_params.radius * s;
	switch (p_params.shape) {
		case EnvironmentCore::SPHERE:
			return std::make_shared<SphereZone>(std::make_shared<SphereShape>(radius), std::make_shared<SphereShape>(radius + p_blend));
		case EnvironmentCore::CAPSULE: {
			// The straight part of the capsule: the half height includes the caps.
			const float straight = std::max(std::max(p_params.half_height * s, radius) - radius, 0.0f);
			return std::make_shared<CapsuleZone>(std::make_shared<CapsuleShape>(radius, straight), std::make_shared<CapsuleShape>(radius + p_blend, straight));
		}
		case EnvironmentCore::CONE: {
			const float height = p_params.cone_height * s;
			return std::make_shared<ConeZone>(std::make_shared<ConeShape>(radius, height), std::make_shared<ConeShape>(radius + p_blend, height + p_blend));
		}
		case EnvironmentCore::BOX:
		default: {
			const AmVector3 &h = p_frame.sdk_box_half;
			return std::make_shared<BoxZone>(std::make_shared<BoxShape>(h[0], h[1], h[2]), std::make_shared<BoxShape>(h[0] + p_blend, h[1] + p_blend, h[2] + p_blend));
		}
	}
}

spatial::ZoneShape make_spatial_zone(const EnvironmentCore::Params &p_params, const EnvironmentCore::Frame &p_frame) {
	const float s = spatial_scale(p_frame.units_per_meter);
	switch (p_params.shape) {
		case EnvironmentCore::SPHERE:
			return spatial::ZoneShape::sphere(p_frame.center, p_params.radius * s);
		case EnvironmentCore::CAPSULE:
			return spatial::ZoneShape::capsule(p_frame.center, p_frame.basis, p_params.radius * s, p_params.half_height * s);
		case EnvironmentCore::CONE:
			return spatial::ZoneShape::cone(p_frame.center, p_frame.basis, p_params.radius * s, p_params.cone_height * s);
		case EnvironmentCore::BOX:
		default:
			return spatial::ZoneShape::box(p_frame.center, p_frame.basis, p_frame.box_half);
	}
}

} // namespace

EnvironmentCore::EnvironmentCore(float p_radius, float p_half_height, float p_cone_height, float p_blend) {
	m_params.radius = p_radius;
	m_params.half_height = p_half_height;
	m_params.cone_height = p_cone_height;
	m_params.blend = p_blend;
}

EnvironmentCore::~EnvironmentCore() {
	stop();
}

void EnvironmentCore::start(uint64_t p_id) {
	if (m_id != 0 || amEngine == nullptr) {
		return;
	}
	m_environment = amEngine->AddEnvironment(static_cast<AmEnvironmentID>(p_id));
	if (!m_environment.Valid()) {
		m_environment = Environment();
		UtilityFunctions::push_error("[Amplitude] could not create environment: increase game.environments in the engine config");
		return;
	}
	m_id = p_id;
}

void EnvironmentCore::stop() {
	if (m_id == 0) {
		return;
	}
	const uint64_t id = m_id;
	m_id = 0;
	m_effect_id = 0;
	// The world drops the zone first: the targets get their factor reset to 0 on the next update.
	amplitude_godot::AmplitudeService::get().spatial().world().remove_environment(id);
	if (amEngine != nullptr) {
		amEngine->RemoveEnvironment(static_cast<AmEnvironmentID>(id));
	}
	m_environment = Environment();
}

void EnvironmentCore::push(const Frame &p_frame) {
	if (m_id == 0) {
		return;
	}
	amplitude_godot::AmplitudeService::get().spatial().world().set_environment(m_id, make_spatial_zone(m_params, p_frame), m_params.blend * spatial_scale(p_frame.units_per_meter));
	// The zone first: SetLocation and SetOrientation dereference it.
	m_environment.SetZone(make_zone(m_params, p_frame, m_params.blend * spatial_scale(p_frame.units_per_meter)));
	m_environment.SetLocation(p_frame.sdk_location);
	m_environment.SetOrientation(p_frame.sdk_orientation);
}

bool EnvironmentCore::apply_effect() {
	if (m_id == 0) {
		return true;
	}
	if (m_effect.is_null() || (m_effect->get_id() == 0 && m_effect->get_name().is_empty())) {
		m_environment.SetEffect(static_cast<const Effect *>(nullptr));
		m_effect_id = 0;
		return true;
	}
	const EffectHandle handle = amplitude_refs::resolve_effect(*m_effect.ptr(), true);
	if (handle == nullptr) {
		// Never keep the previous effect while waiting for the new one's bank.
		m_environment.SetEffect(static_cast<const Effect *>(nullptr));
		m_effect_id = 0;
		return false;
	}
	m_environment.SetEffect(static_cast<const Effect *>(handle));
	m_effect_id = static_cast<uint64_t>(handle->GetId());
	return true;
}

String EnvironmentCore::unresolved_effect_message() const {
	const String what = m_effect->get_id() != 0 ? String::num_int64(m_effect->get_id()) : m_effect->get_name();
	return String("[Amplitude] effect ") + what + " is not in any loaded bank yet; it will be applied when its bank loads";
}

} // namespace godot
