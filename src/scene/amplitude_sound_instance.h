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

#include "scene/editor_outline_2d.h"
#include "scene/obstruction_property.h"
#include "scene/sound_instance_core.h"

#include <godot_cpp/classes/node2d.hpp>
#include <godot_cpp/classes/node3d.hpp>

namespace godot {

// The members shared by AmplitudeSoundInstance2D and AmplitudeSoundInstance3D.
#define AMPLITUDE_SOUND_INSTANCE_DECLS              \
private:                                            \
	AMPLITUDE_OBSTRUCTION_MEMBERS                   \
	SoundInstanceCore _core{ this };                \
                                                    \
protected:                                          \
	static void _bind_methods();                    \
                                                    \
public:                                             \
	void _notification(int p_what);                 \
	void set_weight(float weight);                  \
	float get_weight() const;                       \
	void set_track_orientation(bool track);         \
	bool get_track_orientation() const;             \
	AMPLITUDE_OBSTRUCTION_ACCESSORS                 \
	bool is_bound() const;                          \
	int64_t get_bound_id() const;                   \
	Dictionary get_spatial_state_for_tests() const; \
	SoundInstanceCore *get_instance_core() { return &_core; }

/// One audible position of an emitter's sound: a direct child of an AmplitudeEmitter, listed in its `instances`, or
/// added with add_instance(). It is bound to an SDK channel instance while its emitter plays.
class AmplitudeSoundInstance2D : public Node2D {
	GDCLASS(AmplitudeSoundInstance2D, Node2D);

public:
	AMPLITUDE_OBSTRUCTION_ENUM
	AMPLITUDE_SOUND_INSTANCE_DECLS

	AMPLITUDE_EDITOR_OUTLINE_2D_DECLS
};

class AmplitudeSoundInstance3D : public Node3D {
	GDCLASS(AmplitudeSoundInstance3D, Node3D);

public:
	AMPLITUDE_OBSTRUCTION_ENUM
	AMPLITUDE_SOUND_INSTANCE_DECLS
};

} // namespace godot

VARIANT_ENUM_CAST(godot::AmplitudeSoundInstance2D::ObstructionMode);
VARIANT_ENUM_CAST(godot::AmplitudeSoundInstance3D::ObstructionMode);
