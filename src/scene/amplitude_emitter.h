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
#include "scene/emitter_core.h"
#include "scene/obstruction_property.h"

#include <godot_cpp/classes/node2d.hpp>
#include <godot_cpp/classes/node3d.hpp>

namespace godot {

class AmplitudeEmitter2D : public Node2D, public amplitude_godot::AmplitudeService::Client {
	GDCLASS(AmplitudeEmitter2D, Node2D);

public:
	AMPLITUDE_OBSTRUCTION_ENUM

	enum PlayOn {
		PLAY_ON_NONE,
		PLAY_ON_ENTER_TREE,
		PLAY_ON_READY,
	};

	enum StopOn {
		STOP_ON_NONE,
		STOP_ON_EXIT_TREE,
	};

	enum Spatialization {
		SPATIALIZATION_AUTO,
		SPATIALIZATION_ENTITY,
		SPATIALIZATION_POSITION,
		SPATIALIZATION_NONE,
	};

	enum InstanceMode {
		INSTANCE_MODE_NONE,
		INSTANCE_MODE_BLENDED,
		INSTANCE_MODE_SEPARATE,
	};

private:
	AMPLITUDE_OBSTRUCTION_MEMBERS
	EmitterCore _core{ this };
	Ref<AmplitudeSoundObjectRef> _sound;
	PlayOn _play_on = PLAY_ON_READY;
	StopOn _stop_on = STOP_ON_EXIT_TREE;
	double _stop_fade = 0.0;
	float _gain = 1.0f;
	Spatialization _spatialization = SPATIALIZATION_AUTO;
	bool _attached = true;
	float _directivity = 0.0f;
	float _sharpness = 1.0f;
	float _depth = 0.0f;
	bool _registered = false;
	/// NOTIFICATION_READY has fired once (it does not fire again after a reparent).
	bool _ready_done = false;
	bool _engine_stopping = false;
	/// play() was called before the engine started; it fires once all clients have started.
	bool _play_pending = false;
	InstanceMode _instance_mode = INSTANCE_MODE_NONE;
	Array _instances;
	/// An instance-mode change stopped the sound: it plays again when the channel reports its stop.
	bool _restart_pending = false;

	EmitterSettings settings() const;
	/// The node position in Godot space: Vector3(x, depth, y).
	Vector3 world_position() const;
	void push_private_transform();
	void sync_private_entity();
	/// _process runs only while something needs it: the private entity or an attached POSITION channel.
	void update_process();
	/// Plays as play_on asks: once the banks that are loading are ready.
	void autoplay();
	void post_deferred_play();

protected:
	static void _bind_methods();
	void _notification(int p_what);

public:
	void _on_channel_event(int code);

	void on_engine_started() override;
	void on_engine_stopping() override;
	PackedStringArray _get_configuration_warnings() const override;

	void set_sound(const Ref<AmplitudeSoundObjectRef> &sound);
	Ref<AmplitudeSoundObjectRef> get_sound() const;
	void set_play_on(PlayOn play_on);
	PlayOn get_play_on() const;
	void set_stop_on(StopOn stop_on);
	StopOn get_stop_on() const;
	void set_stop_fade(double fade);
	double get_stop_fade() const;
	void set_gain(float gain);
	float get_gain() const;
	void set_spatialization(Spatialization spatialization);
	Spatialization get_spatialization() const;
	void set_instance_mode(InstanceMode mode);
	InstanceMode get_instance_mode() const;
	void set_instances(const Array &paths);
	Array get_instances() const;
	void add_instance(Node *node);
	void remove_instance(Node *node);
	int get_bound_instance_count() const;
	void set_attached(bool attached);
	bool is_attached() const;
	void set_directivity(float directivity);
	float get_directivity() const;
	void set_directivity_sharpness(float sharpness);
	float get_directivity_sharpness() const;
	void set_depth(float depth);
	float get_depth() const;

	AMPLITUDE_OBSTRUCTION_ACCESSORS

	void play();
	void stop(double fade = -1.0);
	void pause(double fade = 0.0);
	void resume(double fade = 0.0);
	bool is_playing() const;
	Ref<AmplitudeChannel> get_channel() const;

	/// The node whose entity this emitter uses (the ancestor entity, itself for its private entity), or null.
	Node *get_entity_owner_for_tests() const;
	Dictionary get_spatial_state_for_tests() const;
	void run_deferred_play();

	AMPLITUDE_EDITOR_OUTLINE_2D_DECLS
#ifdef TOOLS_ENABLED
	/// The attenuation to outline, in metres as AmplitudeProjectIndex.get_attenuation returns it; {} clears it.
	void _set_editor_attenuation(const Dictionary &p_shape);

private:
	std::optional<amplitude_godot::editor_model::AttenuationShape> _editor_attenuation;
#endif
};

class AmplitudeEmitter3D : public Node3D, public amplitude_godot::AmplitudeService::Client {
	GDCLASS(AmplitudeEmitter3D, Node3D);

public:
	AMPLITUDE_OBSTRUCTION_ENUM

	enum PlayOn {
		PLAY_ON_NONE,
		PLAY_ON_ENTER_TREE,
		PLAY_ON_READY,
	};

	enum StopOn {
		STOP_ON_NONE,
		STOP_ON_EXIT_TREE,
	};

	enum Spatialization {
		SPATIALIZATION_AUTO,
		SPATIALIZATION_ENTITY,
		SPATIALIZATION_POSITION,
		SPATIALIZATION_NONE,
	};

	enum InstanceMode {
		INSTANCE_MODE_NONE,
		INSTANCE_MODE_BLENDED,
		INSTANCE_MODE_SEPARATE,
	};

private:
	AMPLITUDE_OBSTRUCTION_MEMBERS
	EmitterCore _core{ this };
	Ref<AmplitudeSoundObjectRef> _sound;
	PlayOn _play_on = PLAY_ON_READY;
	StopOn _stop_on = STOP_ON_EXIT_TREE;
	double _stop_fade = 0.0;
	float _gain = 1.0f;
	Spatialization _spatialization = SPATIALIZATION_AUTO;
	bool _attached = true;
	float _directivity = 0.0f;
	float _sharpness = 1.0f;
	bool _registered = false;
	/// NOTIFICATION_READY has fired once (it does not fire again after a reparent).
	bool _ready_done = false;
	bool _engine_stopping = false;
	/// play() was called before the engine started; it fires once all clients have started.
	bool _play_pending = false;
	InstanceMode _instance_mode = INSTANCE_MODE_NONE;
	Array _instances;
	/// An instance-mode change stopped the sound: it plays again when the channel reports its stop.
	bool _restart_pending = false;

	EmitterSettings settings() const;
	/// The node position in Godot space: the global origin.
	Vector3 world_position() const;
	void push_private_transform();
	void sync_private_entity();
	/// _process runs only while something needs it: the private entity or an attached POSITION channel.
	void update_process();
	/// Plays as play_on asks: once the banks that are loading are ready.
	void autoplay();
	void post_deferred_play();

protected:
	static void _bind_methods();
	void _notification(int p_what);

public:
	void _on_channel_event(int code);

	void on_engine_started() override;
	void on_engine_stopping() override;
	PackedStringArray _get_configuration_warnings() const override;

	void set_sound(const Ref<AmplitudeSoundObjectRef> &sound);
	Ref<AmplitudeSoundObjectRef> get_sound() const;
	void set_play_on(PlayOn play_on);
	PlayOn get_play_on() const;
	void set_stop_on(StopOn stop_on);
	StopOn get_stop_on() const;
	void set_stop_fade(double fade);
	double get_stop_fade() const;
	void set_gain(float gain);
	float get_gain() const;
	void set_spatialization(Spatialization spatialization);
	Spatialization get_spatialization() const;
	void set_instance_mode(InstanceMode mode);
	InstanceMode get_instance_mode() const;
	void set_instances(const Array &paths);
	Array get_instances() const;
	void add_instance(Node *node);
	void remove_instance(Node *node);
	int get_bound_instance_count() const;
	void set_attached(bool attached);
	bool is_attached() const;
	void set_directivity(float directivity);
	float get_directivity() const;
	void set_directivity_sharpness(float sharpness);
	float get_directivity_sharpness() const;

	AMPLITUDE_OBSTRUCTION_ACCESSORS

	void play();
	void stop(double fade = -1.0);
	void pause(double fade = 0.0);
	void resume(double fade = 0.0);
	bool is_playing() const;
	Ref<AmplitudeChannel> get_channel() const;

	/// The node whose entity this emitter uses (the ancestor entity, itself for its private entity), or null.
	Node *get_entity_owner_for_tests() const;
	Dictionary get_spatial_state_for_tests() const;
	void run_deferred_play();
};

} // namespace godot

VARIANT_ENUM_CAST(godot::AmplitudeEmitter2D::PlayOn);
VARIANT_ENUM_CAST(godot::AmplitudeEmitter2D::StopOn);
VARIANT_ENUM_CAST(godot::AmplitudeEmitter2D::Spatialization);
VARIANT_ENUM_CAST(godot::AmplitudeEmitter3D::PlayOn);
VARIANT_ENUM_CAST(godot::AmplitudeEmitter3D::StopOn);
VARIANT_ENUM_CAST(godot::AmplitudeEmitter3D::Spatialization);
VARIANT_ENUM_CAST(godot::AmplitudeEmitter2D::InstanceMode);
VARIANT_ENUM_CAST(godot::AmplitudeEmitter3D::InstanceMode);
VARIANT_ENUM_CAST(godot::AmplitudeEmitter2D::ObstructionMode);
VARIANT_ENUM_CAST(godot::AmplitudeEmitter3D::ObstructionMode);
