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

#include "editor/editor_registration.h"

#include "editor/amplitude_editor_plugin.h"
#include "editor/amplitude_export_plugin.h"
#include "editor/amplitude_gizmo_plugins.h"
#include "editor/amplitude_project_index.h"
#include "editor/amplitude_project_watcher.h"
#include "editor/amplitude_ref_inspector_plugin.h"
#include "editor/amplitude_ref_property.h"

#include <godot_cpp/classes/editor_plugin_registration.hpp>
#include <godot_cpp/core/class_db.hpp>

void register_editor_scene_classes() {
	GDREGISTER_CLASS(amplitude_godot::editor::AmplitudeProjectIndex);
}

void register_editor_classes() {
	GDREGISTER_INTERNAL_CLASS(amplitude_godot::editor::AmplitudeProjectWatcher);
	GDREGISTER_INTERNAL_CLASS(amplitude_godot::editor::AmplitudeRefProperty);
	GDREGISTER_INTERNAL_CLASS(amplitude_godot::editor::AmplitudeRefInspectorPlugin);
	GDREGISTER_INTERNAL_CLASS(amplitude_godot::editor::AmplitudeExportPlugin);
	GDREGISTER_INTERNAL_CLASS(amplitude_godot::editor::AmplitudeGizmoPluginBase);
	GDREGISTER_INTERNAL_CLASS(amplitude_godot::editor::AmplitudeEmitterGizmoPlugin);
	GDREGISTER_INTERNAL_CLASS(amplitude_godot::editor::AmplitudeRoomGizmoPlugin);
	GDREGISTER_INTERNAL_CLASS(amplitude_godot::editor::AmplitudeEnvironmentGizmoPlugin);
	GDREGISTER_INTERNAL_CLASS(amplitude_godot::editor::AmplitudeSoundInstanceGizmoPlugin);
	GDREGISTER_INTERNAL_CLASS(amplitude_godot::editor::AmplitudeEditorPlugin);
	godot::EditorPlugins::add_by_type<amplitude_godot::editor::AmplitudeEditorPlugin>();
}

void unregister_editor_classes() {
	godot::EditorPlugins::remove_by_type<amplitude_godot::editor::AmplitudeEditorPlugin>();
}
