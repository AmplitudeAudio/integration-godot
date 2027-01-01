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
#include "scene/event_core.h"
#include "scene/obstruction_property.h"

#include <godot_cpp/classes/node2d.hpp>
#include <godot_cpp/classes/node3d.hpp>

namespace godot {

class AmplitudeEvent2D : public Node2D, public amplitude_godot::AmplitudeService::Client {
	GDCLASS(AmplitudeEvent2D, Node2D);

public:
	AMPLITUDE_OBSTRUCTION_ENUM

	enum TriggerOn {
		TRIGGER_ON_NONE,
		TRIGGER_ON_ENTER_TREE,
		TRIGGER_ON_READY,
	};

	enum CancelOn {
		CANCEL_ON_NONE,
		CANCEL_ON_EXIT_TREE,
	};

private:
	AMPLITUDE_OBSTRUCTION_MEMBERS
	EventCore _core{ this };
	Ref<AmplitudeEventRef> _event;
	TriggerOn _trigger_on = TRIGGER_ON_NONE;
	CancelOn _cancel_on = CANCEL_ON_EXIT_TREE;
	float _directivity = 0.0f;
	float _sharpness = 1.0f;
	float _depth = 0.0f;
	bool _registered = false;
	bool _engine_stopping = false;
	/// The post that fires the pending triggers is queued.
	bool _deferred_posted = false;

	void push_private_transform();
	void sync_private_entity();
	/// _process runs only while the private entity exists.
	void update_process();
	/// Triggers as trigger_on asks: once the banks that are loading are ready.
	void autotrigger();
	void post_deferred_triggers();

protected:
	static void _bind_methods();
	void _notification(int p_what);

public:
	void _on_handle_finished(bool aborted, int64_t handle_id);

	void on_engine_started() override;
	void on_engine_stopping() override;
	PackedStringArray _get_configuration_warnings() const override;

	void set_event(const Ref<AmplitudeEventRef> &event);
	Ref<AmplitudeEventRef> get_event() const;
	void set_trigger_on(TriggerOn trigger_on);
	TriggerOn get_trigger_on() const;
	void set_cancel_on(CancelOn cancel_on);
	CancelOn get_cancel_on() const;
	void set_directivity(float directivity);
	float get_directivity() const;
	void set_directivity_sharpness(float sharpness);
	float get_directivity_sharpness() const;
	void set_depth(float depth);
	float get_depth() const;

	AMPLITUDE_OBSTRUCTION_ACCESSORS

	Ref<AmplitudeEventHandle> trigger();
	void cancel_all();
	bool is_running() const;

	/// The node whose entity the events use (the ancestor entity, itself for its private entity), or null.
	Node *get_entity_owner_for_tests() const;
	Dictionary get_spatial_state_for_tests() const;
	/// Fires the triggers that were requested before the engine ran.
	void run_deferred_triggers();
};

class AmplitudeEvent3D : public Node3D, public amplitude_godot::AmplitudeService::Client {
	GDCLASS(AmplitudeEvent3D, Node3D);

public:
	AMPLITUDE_OBSTRUCTION_ENUM

	enum TriggerOn {
		TRIGGER_ON_NONE,
		TRIGGER_ON_ENTER_TREE,
		TRIGGER_ON_READY,
	};

	enum CancelOn {
		CANCEL_ON_NONE,
		CANCEL_ON_EXIT_TREE,
	};

private:
	AMPLITUDE_OBSTRUCTION_MEMBERS
	EventCore _core{ this };
	Ref<AmplitudeEventRef> _event;
	TriggerOn _trigger_on = TRIGGER_ON_NONE;
	CancelOn _cancel_on = CANCEL_ON_EXIT_TREE;
	float _directivity = 0.0f;
	float _sharpness = 1.0f;
	bool _registered = false;
	bool _engine_stopping = false;
	/// The post that fires the pending triggers is queued.
	bool _deferred_posted = false;

	void push_private_transform();
	void sync_private_entity();
	/// _process runs only while the private entity exists.
	void update_process();
	/// Triggers as trigger_on asks: once the banks that are loading are ready.
	void autotrigger();
	void post_deferred_triggers();

protected:
	static void _bind_methods();
	void _notification(int p_what);

public:
	void _on_handle_finished(bool aborted, int64_t handle_id);

	void on_engine_started() override;
	void on_engine_stopping() override;
	PackedStringArray _get_configuration_warnings() const override;

	void set_event(const Ref<AmplitudeEventRef> &event);
	Ref<AmplitudeEventRef> get_event() const;
	void set_trigger_on(TriggerOn trigger_on);
	TriggerOn get_trigger_on() const;
	void set_cancel_on(CancelOn cancel_on);
	CancelOn get_cancel_on() const;
	void set_directivity(float directivity);
	float get_directivity() const;
	void set_directivity_sharpness(float sharpness);
	float get_directivity_sharpness() const;

	AMPLITUDE_OBSTRUCTION_ACCESSORS

	Ref<AmplitudeEventHandle> trigger();
	void cancel_all();
	bool is_running() const;

	/// The node whose entity the events use (the ancestor entity, itself for its private entity), or null.
	Node *get_entity_owner_for_tests() const;
	Dictionary get_spatial_state_for_tests() const;
	/// Fires the triggers that were requested before the engine ran.
	void run_deferred_triggers();
};

} // namespace godot

VARIANT_ENUM_CAST(godot::AmplitudeEvent2D::TriggerOn);
VARIANT_ENUM_CAST(godot::AmplitudeEvent2D::CancelOn);
VARIANT_ENUM_CAST(godot::AmplitudeEvent3D::TriggerOn);
VARIANT_ENUM_CAST(godot::AmplitudeEvent3D::CancelOn);
VARIANT_ENUM_CAST(godot::AmplitudeEvent2D::ObstructionMode);
VARIANT_ENUM_CAST(godot::AmplitudeEvent3D::ObstructionMode);
