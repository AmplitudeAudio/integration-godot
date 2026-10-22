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

#include "scene/node_occlusion_source.h"
#include "spatial/occlusion_processor.h"
#include "spatial/spatial_processor.h"

#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/variant/dictionary.hpp>

#include <SparkyStudios/Audio/Amplitude/Amplitude.h>

#include <cstdint>

namespace godot {

/// The SDK side of one AmplitudeSoundInstance2D/3D node. Not a Godot class. Main thread only.
/// An instance is bound to at most one emitter at a time (bind() refuses a second one). While bound it is a spatial
/// target (SEPARATE mode only: rooms are per instance there) and, when its obstruction mode is not None, an occlusion
/// source. Unbinding is keyed on "bound", never on the validity of the SDK handle: the SDK invalidates an instance
/// handle when the channel drops it.
class SoundInstanceCore {
public:
	explicit SoundInstanceCore(Node *owner);
	~SoundInstanceCore();
	SoundInstanceCore(const SoundInstanceCore &) = delete;
	SoundInstanceCore &operator=(const SoundInstanceCore &) = delete;

	/// AddInstance at the owner node's current position. False when the instance is already bound, the engine is not
	/// running or the SDK refused (more than kAmMaxChannelInstances instances).
	bool bind(const SparkyStudios::Audio::Amplitude::Channel &channel, void *owner_emitter, bool separate);
	/// Unregisters the adapters and forgets the SDK instance. remove_from_channel also calls RemoveInstance, which is
	/// only valid while the channel plays: pass false once the channel stopped, ended or the engine is stopping.
	void unbind(bool remove_from_channel = true);

	bool is_bound() const { return m_bound; }
	/// Identity of the emitter this instance is bound to (never dereferenced), or nullptr.
	void *bound_owner() const { return m_bound ? m_owner_emitter : nullptr; }
	int64_t bound_id() const { return m_bound ? static_cast<int64_t>(m_id) : 0; }

	/// The height of the 2D plane for a 2D instance: the depth of the emitter it is bound to.
	void set_depth(float depth) { m_depth = depth; }
	void set_weight(float weight);
	float weight() const { return m_weight; }
	void set_track_orientation(bool track);
	bool track_orientation() const { return m_track_orientation; }
	/// Applied while bound; stored otherwise.
	void set_obstruction(amplitude_godot::spatial::ObstructionMode mode, uint32_t mask);

	/// Pushes the owner node's global transform (location, plus orientation when tracked) to the SDK instance.
	void push_transform();

	/// {bound, instance_id, weight, room_id, obstruction, occlusion}, read back from the SDK instance.
	Dictionary spatial_state() const;

private:
	class Target final : public amplitude_godot::spatial::SpatialTarget {
	public:
		explicit Target(SoundInstanceCore &core) :
				m_core(core) {}
		amplitude_godot::spatial::Vec3 spatial_location() const override { return m_location; }
		void apply_room(uint64_t room_id) override;
		void apply_environment_factor(uint64_t, float) override {}
		void set_location(const amplitude_godot::spatial::Vec3 &location) { m_location = location; }

	private:
		SoundInstanceCore &m_core;
		amplitude_godot::spatial::Vec3 m_location;
	};

	class OcclusionAdapter final : public NodeOcclusionSource {
	public:
		explicit OcclusionAdapter(SoundInstanceCore &core) :
				m_core(core) {}
		amplitude_godot::spatial::Vec3 occlusion_location() const override { return m_core.m_target.spatial_location(); }
		amplitude_godot::spatial::ObstructionMode obstruction_mode() const override { return m_core.m_mode; }
		bool is_occlusion_active() const override { return m_core.live(); }
		void apply_occlusion(float obstruction, float occlusion) override;
		Node *occlusion_node() const override { return m_core.m_node; }
		uint32_t obstruction_mask() const override { return m_core.m_mask; }

	private:
		SoundInstanceCore &m_core;
	};

	/// True while the SDK instance may be used: bound, same engine session, and the handle still valid.
	bool live() const;
	void register_source();
	void unregister_source(bool write_zero);
	void register_target();
	void unregister_target();
	void update_location();
	void push_orientation();

	Node *m_node;
	SparkyStudios::Audio::Amplitude::Channel m_channel;
	SparkyStudios::Audio::Amplitude::ChannelInstance m_instance;
	uint64_t m_id = 0;
	uint64_t m_session = 0;
	void *m_owner_emitter = nullptr;
	bool m_bound = false;
	bool m_separate = false;
	float m_depth = 0.0f;
	float m_weight = 1.0f;
	bool m_track_orientation = false;
	Target m_target{ *this };
	OcclusionAdapter m_occlusion{ *this };
	amplitude_godot::spatial::ObstructionMode m_mode = amplitude_godot::spatial::ObstructionMode::None;
	uint32_t m_mask = 0xFFFFFFFF;
	/// The processors the adapters were added to, so unregistering never needs the service (it may be gone at exit).
	amplitude_godot::spatial::OcclusionProcessor *m_sources = nullptr;
	amplitude_godot::spatial::SpatialProcessor *m_targets = nullptr;
};

/// The core of a sound instance node (AmplitudeSoundInstance2D/3D), or nullptr for any other node.
SoundInstanceCore *get_sound_instance_core(Node *node);
/// A sound instance node that is in the tree and visible there: the only kind an emitter binds.
bool is_sound_instance_eligible(Node *node);

} // namespace godot
