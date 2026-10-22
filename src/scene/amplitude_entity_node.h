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

#include "runtime/amplitude_service.h"
#include "scene/entity_core.h"

#include <godot_cpp/classes/node2d.hpp>
#include <godot_cpp/classes/node3d.hpp>

namespace godot {

/// A standalone SDK entity that follows its 2D node. Emitters and events below it share its core.
class AmplitudeEntity2D : public Node2D, public amplitude_godot::AmplitudeService::Client {
	GDCLASS(AmplitudeEntity2D, Node2D);

	EntityCore _core{ this };
	float _directivity = 0.0f;
	float _sharpness = 1.0f;
	/// Height of the 2D plane, in Godot 2D units: scaled by units_per_meter exactly like x and y.
	float _depth = 0.0f;
	bool _registered = false;

protected:
	static void _bind_methods();

public:
	void _notification(int p_what);

	void on_engine_started() override;
	void on_engine_stopping() override;

	void set_directivity(float directivity);
	float get_directivity() const;
	void set_directivity_sharpness(float sharpness);
	float get_directivity_sharpness() const;
	void set_depth(float depth);
	float get_depth() const;

	EntityCore *get_entity_core() { return &_core; }
	Dictionary get_spatial_state_for_tests() const { return _core.spatial_state(); }
};

/// A standalone SDK entity that follows its 3D node. Emitters and events below it share its core.
class AmplitudeEntity3D : public Node3D, public amplitude_godot::AmplitudeService::Client {
	GDCLASS(AmplitudeEntity3D, Node3D);

	EntityCore _core{ this };
	float _directivity = 0.0f;
	float _sharpness = 1.0f;
	bool _registered = false;

protected:
	static void _bind_methods();

public:
	void _notification(int p_what);

	void on_engine_started() override;
	void on_engine_stopping() override;

	void set_directivity(float directivity);
	float get_directivity() const;
	void set_directivity_sharpness(float sharpness);
	float get_directivity_sharpness() const;

	EntityCore *get_entity_core() { return &_core; }
	Dictionary get_spatial_state_for_tests() const { return _core.spatial_state(); }
};

} // namespace godot
