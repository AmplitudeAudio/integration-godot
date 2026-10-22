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

#include "scene/instance_generator_core.h"

#include <godot_cpp/classes/node2d.hpp>
#include <godot_cpp/classes/node3d.hpp>
#include <godot_cpp/variant/packed_vector2_array.hpp>
#include <godot_cpp/variant/packed_vector3_array.hpp>

namespace godot {

// The members shared by the four generators. `GEN_DIM_3D` is the dimension of the core.
#define AMPLITUDE_INSTANCE_GENERATOR_DECLS(p_is_3d)                  \
private:                                                             \
	InstanceGeneratorCore _generator{ this, p_is_3d };               \
	NodePath _emitter;                                               \
	float _weight = 1.0f;                                            \
	bool _generate_on_ready = true;                                  \
                                                                     \
protected:                                                           \
	static void _bind_methods();                                     \
                                                                     \
public:                                                              \
	void _notification(int p_what);                                  \
	PackedStringArray _get_configuration_warnings() const override;  \
	void set_emitter(const NodePath &emitter);                       \
	NodePath get_emitter() const;                                    \
	void set_weight(float weight);                                   \
	float get_weight() const;                                        \
	void set_generate_on_ready(bool generate);                       \
	bool get_generate_on_ready() const;                              \
	void generate();                                                 \
	void clear();                                                    \
	int get_generated_count() const;

#define AMPLITUDE_PATH_GENERATOR_DECLS(p_default_spacing)            \
private:                                                             \
	float _spacing = p_default_spacing;                              \
	int _samples_per_segment = 16;                                   \
	bool _closed = false;                                            \
                                                                     \
public:                                                              \
	void set_spacing(float spacing);                                 \
	float get_spacing() const;                                       \
	void set_samples_per_segment(int samples);                       \
	int get_samples_per_segment() const;                             \
	void set_closed(bool closed);                                    \
	bool is_closed() const;

/// Spawns an AmplitudeSoundInstance3D at each of its local points and registers them with an AmplitudeEmitter3D.
class AmplitudePointInstanceGenerator3D : public Node3D {
	GDCLASS(AmplitudePointInstanceGenerator3D, Node3D);
	PackedVector3Array _points;
	AMPLITUDE_INSTANCE_GENERATOR_DECLS(true)
	void set_points(const PackedVector3Array &points);
	PackedVector3Array get_points() const;
};

class AmplitudePointInstanceGenerator2D : public Node2D {
	GDCLASS(AmplitudePointInstanceGenerator2D, Node2D);
	PackedVector2Array _points;
	AMPLITUDE_INSTANCE_GENERATOR_DECLS(false)
	void set_points(const PackedVector2Array &points);
	PackedVector2Array get_points() const;
};

/// As the point generator, but the points are sampled along the parent Path3D at equal arc-length spacing.
class AmplitudePathInstanceGenerator3D : public Node3D {
	GDCLASS(AmplitudePathInstanceGenerator3D, Node3D);
	AMPLITUDE_INSTANCE_GENERATOR_DECLS(true)
	AMPLITUDE_PATH_GENERATOR_DECLS(5.0f)
};

class AmplitudePathInstanceGenerator2D : public Node2D {
	GDCLASS(AmplitudePathInstanceGenerator2D, Node2D);
	AMPLITUDE_INSTANCE_GENERATOR_DECLS(false)
	AMPLITUDE_PATH_GENERATOR_DECLS(500.0f)
};

} // namespace godot
