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

#include "editor/amplitude_export_plugin.h"
#include "editor/amplitude_gizmo_plugins.h"
#include "editor/amplitude_project_watcher.h"
#include "editor/amplitude_ref_inspector_plugin.h"

#include <godot_cpp/classes/editor_plugin.hpp>
#include <godot_cpp/classes/timer.hpp>
#include <godot_cpp/variant/typed_array.hpp>

#include <vector>

namespace amplitude_godot::editor {

/// The Amplitude editor integration. Editor builds only; later tasks add the project index, inspectors and gizmos.
class AmplitudeEditorPlugin : public godot::EditorPlugin {
	GDCLASS(AmplitudeEditorPlugin, godot::EditorPlugin)

public:
	void _enter_tree() override;
	void _exit_tree() override;

protected:
	static void _bind_methods();

public:
	/// Redraws the gizmos of every emitter in the edited scene (the project index changed).
	void _refresh_gizmos();
	/// Switches the 2D outlines from the previous selection's nodes to the new selection's.
	void _on_selection_changed();
	/// Re-injects the attenuation into the selected 2D emitters (the project index changed).
	void _refresh_selected_emitters();

private:
	template <typename T>
	void add_gizmo(godot::Ref<T> &r_plugin);
	template <typename T>
	void remove_gizmo(godot::Ref<T> &r_plugin);

	void set_outlines_selected(const std::vector<uint64_t> &p_ids, bool p_selected);

	AmplitudeProjectWatcher *watcher_ = nullptr;
	/// The 2D nodes whose outline is on, by instance id: a node can be freed between two selection changes.
	std::vector<uint64_t> outlined_;
	std::vector<uint64_t> gizmo_selected_; // selected Amplitude 3D nodes, by instance id
	bool selection_connected_ = false;
	godot::Timer *timer_ = nullptr;
	godot::Ref<AmplitudeRefInspectorPlugin> inspector_;
	godot::Ref<AmplitudeExportPlugin> export_plugin_;
	godot::Ref<AmplitudeEmitterGizmoPlugin> emitter_gizmo_;
	godot::Ref<AmplitudeRoomGizmoPlugin> room_gizmo_;
	godot::Ref<AmplitudeEnvironmentGizmoPlugin> environment_gizmo_;
	godot::Ref<AmplitudeSoundInstanceGizmoPlugin> instance_gizmo_;
};

} // namespace amplitude_godot::editor
