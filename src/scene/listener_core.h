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

#include "spatial/spatial_types.h"

#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/variant/transform2d.hpp>
#include <godot_cpp/variant/transform3d.hpp>

#include <SparkyStudios/Audio/Amplitude/Amplitude.h>

#include <cstdint>

namespace godot {

/// Owns one SDK Listener for a node, plus the default-listener bookkeeping. Not a Godot class. Main thread only.
/// Nodes call register_node() when they enter the tree (outside the editor) and unregister_node() when they leave;
/// the registry of registered cores drives is_default exclusivity and any_registered().
class ListenerCore {
public:
	ListenerCore() = default;
	~ListenerCore();
	ListenerCore(const ListenerCore &) = delete;
	ListenerCore &operator=(const ListenerCore &) = delete;

	void register_node();
	void unregister_node();

	/// AddListener (SDK engine must be running); applies directivity and the default flag.
	void create(uint64_t id);
	/// Clears the SDK default when it is this listener, then RemoveListener. Safe to call repeatedly.
	void release();
	bool valid() const;

	/// Setting true clears the flag of every other registered listener through its own set_default(false).
	void set_default(bool is_default);
	bool is_default() const { return m_is_default; }

	void set_directivity(float directivity, float sharpness);

	/// The node this core belongs to (set by the listener nodes), or nullptr.
	void set_owner(Node *owner) { m_owner = owner; }
	Node *owner() const { return m_owner; }
	/// Where the node was last seen, in spatial space (metres).
	const amplitude_godot::spatial::Vec3 &spatial_location() const { return m_location; }
	/// The registered core whose is_default() is true, or nullptr.
	static ListenerCore *default_core();

	void push_transform_3d(const Transform3D &xform, float units_per_meter);
	/// depth is the height of the 2D plane: Vector2(x, y) maps to Vector3(x, depth, y).
	void push_transform_2d(const Transform2D &xform, float depth, float units_per_meter);

	/// True when at least one listener node is registered while the engine runs.
	static bool any_registered();
	/// Pushes the "no listener" warning when none is registered; at most once per engine session.
	static void warn_if_none();
	/// Re-arms warn_if_none(); called at engine start.
	static void reset_warning();

private:
	void apply_default();
	void clear_default();

	SparkyStudios::Audio::Amplitude::Listener m_listener;
	bool m_is_default = false;
	bool m_registered = false;
	Node *m_owner = nullptr;
	amplitude_godot::spatial::Vec3 m_location;
	float m_directivity = 0.0f;
	float m_sharpness = 1.0f;
};

} // namespace godot
