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
#include <godot_cpp/variant/node_path.hpp>
#include <godot_cpp/variant/vector2.hpp>
#include <godot_cpp/variant/vector3.hpp>

#include <cstdint>
#include <vector>

namespace godot {

/// The generated-instance bookkeeping shared by the four instance generators. Not a Godot class. Main thread only.
/// It resolves the target emitter, spawns ownerless AmplitudeSoundInstance children and takes them out again.
class InstanceGeneratorCore {
public:
	explicit InstanceGeneratorCore(Node *owner, bool is_3d) :
			m_owner(owner), m_is_3d(is_3d) {}

	/// The emitter at the path, of this core's dimension, or null (no error is logged).
	Node *find_emitter(const NodePath &path) const;
	/// A warning for the editor when find_emitter() would return null; empty when the path is fine.
	String emitter_warning(const NodePath &path) const;

	/// Removes the previous instances, then logs one error and returns null when the emitter is unusable.
	Node *begin_generation(const NodePath &path);
	/// Adds one instance child at the local position (3D: p_position; 2D: its x and y) and binds it to the emitter.
	/// Past kAmMaxChannelInstances instances of one generation nothing is spawned, and one warning is logged.
	void spawn(Node *emitter, const Vector3 &position, float weight);
	/// Takes the instances out of the emitter and frees them. on_exit: the owner is leaving the tree, so its children
	/// are already out of it and only need freeing.
	void clear(bool on_exit = false);
	int count() const;

private:
	Node *m_owner;
	bool m_is_3d;
	uint64_t m_emitter_id = 0;
	std::vector<uint64_t> m_ids;
	bool m_cap_warned = false;
};

} // namespace godot
