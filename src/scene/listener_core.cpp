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

#include "scene/listener_core.h"

#include "runtime/amplitude_service.h"
#include "scene/scene_transforms.h"
#include "scene/spatial_convert.h"

#include <godot_cpp/variant/utility_functions.hpp>

#include <algorithm>
#include <vector>

namespace godot {

using namespace SparkyStudios::Audio::Amplitude;
using amplitude_godot::AmplitudeService;

namespace {
std::vector<ListenerCore *> &registry() {
	static std::vector<ListenerCore *> instance;
	return instance;
}

bool g_warned_none = false;
} // namespace

ListenerCore::~ListenerCore() {
	unregister_node();
}

void ListenerCore::register_node() {
	if (m_registered) {
		return;
	}
	m_registered = true;
	registry().push_back(this);
}

void ListenerCore::unregister_node() {
	if (!m_registered) {
		return;
	}
	m_registered = false;
	auto &r = registry();
	r.erase(std::remove(r.begin(), r.end(), this), r.end());
}

void ListenerCore::create(uint64_t id) {
	if (m_listener.Valid() || amEngine == nullptr) {
		return;
	}
	m_listener = amEngine->AddListener(static_cast<AmListenerID>(id));
	if (!m_listener.Valid()) {
		UtilityFunctions::push_error("[Amplitude] Cannot create the listener: the listener pool is exhausted.");
		return;
	}
	m_listener.SetDirectivity(m_directivity, m_sharpness);
	apply_default();
}

void ListenerCore::release() {
	if (!m_listener.Valid()) {
		return;
	}
	if (amEngine != nullptr) {
		clear_default();
		amEngine->RemoveListener(m_listener.GetId());
	}
	m_listener.Clear();
}

bool ListenerCore::valid() const {
	return m_listener.Valid();
}

void ListenerCore::clear_default() {
	// Only unset the default when it is still this listener.
	const Listener current = amEngine->GetDefaultListener();
	if (m_listener.Valid() && current.Valid() && current.GetId() == m_listener.GetId()) {
		amEngine->SetDefaultListener(static_cast<const Listener *>(nullptr));
	}
}

void ListenerCore::apply_default() {
	if (m_listener.Valid() && m_is_default) {
		// Keep the flags consistent with the SDK: only one listener is the default.
		for (ListenerCore *other : registry()) {
			if (other != this && other->m_is_default) {
				other->set_default(false);
			}
		}
		amEngine->SetDefaultListener(m_listener.GetId());
	}
}

void ListenerCore::set_default(bool is_default) {
	const bool was_default = m_is_default;
	m_is_default = is_default;
	if (!m_listener.Valid()) {
		if (is_default) {
			// Not live yet: still make the other registered listeners give up the flag.
			for (ListenerCore *other : registry()) {
				if (other != this && m_registered && other->m_is_default) {
					other->set_default(false);
				}
			}
		}
		return;
	}
	if (is_default) {
		apply_default();
	} else if (was_default) {
		clear_default();
	}
}

void ListenerCore::set_directivity(float directivity, float sharpness) {
	m_directivity = directivity;
	m_sharpness = sharpness;
	if (m_listener.Valid()) {
		m_listener.SetDirectivity(m_directivity, m_sharpness);
	}
}

void ListenerCore::push_transform_3d(const Transform3D &xform, float units_per_meter) {
	m_location = to_spatial(xform.origin, units_per_meter);
	if (!m_listener.Valid()) {
		return;
	}
	m_listener.SetLocation(amplitude_godot::to_am_position(xform.origin, units_per_meter));
	m_listener.SetOrientation(amplitude_godot::to_am_orientation(xform.basis));
}

void ListenerCore::push_transform_2d(const Transform2D &xform, float depth, float units_per_meter) {
	m_location = to_spatial_2d(xform.columns[2], depth, units_per_meter);
	if (!m_listener.Valid()) {
		return;
	}
	m_listener.SetLocation(amplitude_godot::scene_position(xform, depth, units_per_meter));
	m_listener.SetOrientation(amplitude_godot::scene_orientation(xform));
}

ListenerCore *ListenerCore::default_core() {
	for (ListenerCore *core : registry()) {
		if (core->m_is_default) {
			return core;
		}
	}
	return nullptr;
}

bool ListenerCore::any_registered() {
	return AmplitudeService::get().is_running() && !registry().empty();
}

void ListenerCore::warn_if_none() {
	if (!AmplitudeService::get().is_running() || !registry().empty() || g_warned_none) {
		return;
	}
	g_warned_none = true;
	UtilityFunctions::push_warning("[Amplitude] no listener in the scene; sounds will not be audible");
}

void ListenerCore::reset_warning() {
	g_warned_none = false;
}

} // namespace godot
