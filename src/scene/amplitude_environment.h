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
#include "scene/editor_outline_2d.h"
#include "scene/environment_core.h"
#include "types/amplitude_refs.h"

#include <godot_cpp/classes/node2d.hpp>
#include <godot_cpp/classes/node3d.hpp>
#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/vector2.hpp>
#include <godot_cpp/variant/vector3.hpp>

namespace godot {

/// A zone (box, sphere, capsule or cone) in 3D with a blend distance and an effect. The plugin computes the factor of
/// every entity from the zone and pushes it to the SDK.
class AmplitudeEnvironment3D : public Node3D, public amplitude_godot::AmplitudeService::Client {
	GDCLASS(AmplitudeEnvironment3D, Node3D);

public:
	enum Shape {
		SHAPE_BOX,
		SHAPE_SPHERE,
		SHAPE_CAPSULE,
		SHAPE_CONE,
	};

private:
	EnvironmentCore _core{ 2.0f, 4.0f, 6.0f, 1.0f };
	Vector3 _size{ 4, 3, 4 };
	bool _registered = false;
	bool _effect_warned = false;

	void _refresh_effect();
	void _disconnect_bank_signal();

protected:
	static void _bind_methods();
	void _validate_property(PropertyInfo &p_property) const;

public:
	AmplitudeEnvironment3D();

	void _notification(int p_what);
	void on_engine_started() override;
	void on_engine_stopping() override;

	void set_shape(Shape p_shape);
	Shape get_shape() const;
	void set_size(const Vector3 &p_size);
	Vector3 get_size() const;
	void set_radius(float p_radius);
	float get_radius() const;
	void set_half_height(float p_half_height);
	float get_half_height() const;
	void set_height(float p_height);
	float get_height() const;
	void set_blend_distance(float p_blend);
	float get_blend_distance() const;
	void set_effect(const Ref<AmplitudeEffectRef> &p_effect);
	Ref<AmplitudeEffectRef> get_effect() const;

	bool is_valid() const { return _core.valid(); }
	int64_t get_environment_id() const { return static_cast<int64_t>(_core.id()); }
	Dictionary get_spatial_state_for_tests() const;
	/// Target of the singleton's bank_loaded signal: connected by name, so it has to be bound.
	void _on_bank_loaded(const String &p_file);

	void push();
};

/// A zone in 2D. size is (length along forward, width across); box_height runs along the depth axis.
class AmplitudeEnvironment2D : public Node2D, public amplitude_godot::AmplitudeService::Client {
	GDCLASS(AmplitudeEnvironment2D, Node2D);

public:
	enum Shape {
		SHAPE_BOX,
		SHAPE_SPHERE,
		SHAPE_CAPSULE,
		SHAPE_CONE,
	};

private:
	EnvironmentCore _core{ 200.0f, 400.0f, 600.0f, 100.0f };
	Vector2 _size{ 400, 400 };
	float _box_height = 300.0f;
	bool _registered = false;
	bool _effect_warned = false;

	void _refresh_effect();
	void _disconnect_bank_signal();

protected:
	static void _bind_methods();
	void _validate_property(PropertyInfo &p_property) const;

public:
	AmplitudeEnvironment2D();

	void _notification(int p_what);
	void on_engine_started() override;
	void on_engine_stopping() override;

	void set_shape(Shape p_shape);
	Shape get_shape() const;
	void set_size(const Vector2 &p_size);
	Vector2 get_size() const;
	void set_box_height(float p_box_height);
	float get_box_height() const;
	void set_radius(float p_radius);
	float get_radius() const;
	void set_half_height(float p_half_height);
	float get_half_height() const;
	void set_height(float p_height);
	float get_height() const;
	void set_blend_distance(float p_blend);
	float get_blend_distance() const;
	void set_effect(const Ref<AmplitudeEffectRef> &p_effect);
	Ref<AmplitudeEffectRef> get_effect() const;

	bool is_valid() const { return _core.valid(); }
	int64_t get_environment_id() const { return static_cast<int64_t>(_core.id()); }
	Dictionary get_spatial_state_for_tests() const;
	/// Target of the singleton's bank_loaded signal: connected by name, so it has to be bound.
	void _on_bank_loaded(const String &p_file);

	void push();

	AMPLITUDE_EDITOR_OUTLINE_2D_DECLS
};

} // namespace godot

VARIANT_ENUM_CAST(godot::AmplitudeEnvironment3D::Shape);
VARIANT_ENUM_CAST(godot::AmplitudeEnvironment2D::Shape);
