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

#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/variant/transform2d.hpp>
#include <godot_cpp/variant/transform3d.hpp>

#include <SparkyStudios/Audio/Amplitude/Amplitude.h>

#include <cstdint>

namespace godot {

/// Owns one SDK Entity for a node. Not a Godot class. Main thread only.
/// Borrowers (emitters, events below an AmplitudeEntity) must not cache an EntityCore* or copy
/// sdk() across frames: the owner may release or be freed at any time. Re-resolve with
/// find_ancestor_entity() at each use.
/// The entity exists between create() and release() (or engine shutdown, see release()).
class EntityCore {
public:
	explicit EntityCore(Node *owner);
	~EntityCore() = default;
	EntityCore(const EntityCore &) = delete;
	EntityCore &operator=(const EntityCore &) = delete;

	/// AddEntity. Pushes one error when the entity pool is exhausted; the core then stays invalid.
	void create(uint64_t id);
	/// RemoveEntity if created. Safe to call repeatedly.
	void release();

	bool valid() const;
	SparkyStudios::Audio::Amplitude::Entity &sdk();
	const SparkyStudios::Audio::Amplitude::Entity &sdk() const;

	void push_transform_3d(const Transform3D &xform, float units_per_meter);
	/// depth is the height of the 2D plane: Vector2(x, y) maps to Vector3(x, depth, y).
	void push_transform_2d(const Transform2D &xform, float depth, float units_per_meter);

	/// Applied right away when the entity is live; stored and applied by create() otherwise.
	void set_directivity(float directivity, float sharpness);

private:
	SparkyStudios::Audio::Amplitude::Entity m_entity;
	float m_directivity = 0.0f;
	float m_sharpness = 1.0f;
};

/// The core of the nearest AmplitudeEntity2D/3D ancestor of from (from itself is not considered),
/// or nullptr.
EntityCore *find_ancestor_entity(Node *from);

} // namespace godot
