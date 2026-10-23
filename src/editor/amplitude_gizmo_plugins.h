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

#include "spatial/spatial_math.h"

#include <godot_cpp/classes/editor_node3d_gizmo.hpp>
#include <godot_cpp/classes/editor_node3d_gizmo_plugin.hpp>
#include <godot_cpp/classes/node3d.hpp>

namespace amplitude_godot::editor {

/// Shared drawing helpers: the selection check and the scale-free outline of a local-space shape.
class AmplitudeGizmoPluginBase : public godot::EditorNode3DGizmoPlugin {
	GDCLASS(AmplitudeGizmoPluginBase, godot::EditorNode3DGizmoPlugin)

protected:
	static void _bind_methods() {}

	static float units_per_meter();
	static bool is_selected(godot::Node3D *p_node);
	/// Adds the outline of p_shape (local space, Godot units) to the gizmo, ignoring the node scale. A zero scale
	/// component draws nothing.
	void draw_shape(const godot::Ref<godot::EditorNode3DGizmo> &p_gizmo, const spatial::ZoneShape &p_shape, const godot::String &p_material);
};

/// Attenuation zones of an AmplitudeEmitter3D's sound.
class AmplitudeEmitterGizmoPlugin : public AmplitudeGizmoPluginBase {
	GDCLASS(AmplitudeEmitterGizmoPlugin, AmplitudeGizmoPluginBase)

public:
	AmplitudeEmitterGizmoPlugin();
	bool _has_gizmo(godot::Node3D *p_for_node_3d) const override;
	godot::String _get_gizmo_name() const override;
	void _redraw(const godot::Ref<godot::EditorNode3DGizmo> &p_gizmo) override;

protected:
	static void _bind_methods() {}
};

class AmplitudeRoomGizmoPlugin : public AmplitudeGizmoPluginBase {
	GDCLASS(AmplitudeRoomGizmoPlugin, AmplitudeGizmoPluginBase)

public:
	AmplitudeRoomGizmoPlugin();
	bool _has_gizmo(godot::Node3D *p_for_node_3d) const override;
	godot::String _get_gizmo_name() const override;
	void _redraw(const godot::Ref<godot::EditorNode3DGizmo> &p_gizmo) override;

protected:
	static void _bind_methods() {}
};

class AmplitudeEnvironmentGizmoPlugin : public AmplitudeGizmoPluginBase {
	GDCLASS(AmplitudeEnvironmentGizmoPlugin, AmplitudeGizmoPluginBase)

public:
	AmplitudeEnvironmentGizmoPlugin();
	bool _has_gizmo(godot::Node3D *p_for_node_3d) const override;
	godot::String _get_gizmo_name() const override;
	void _redraw(const godot::Ref<godot::EditorNode3DGizmo> &p_gizmo) override;

protected:
	static void _bind_methods() {}
};

class AmplitudeSoundInstanceGizmoPlugin : public AmplitudeGizmoPluginBase {
	GDCLASS(AmplitudeSoundInstanceGizmoPlugin, AmplitudeGizmoPluginBase)

public:
	AmplitudeSoundInstanceGizmoPlugin();
	bool _has_gizmo(godot::Node3D *p_for_node_3d) const override;
	godot::String _get_gizmo_name() const override;
	void _redraw(const godot::Ref<godot::EditorNode3DGizmo> &p_gizmo) override;

protected:
	static void _bind_methods() {}
};

} // namespace amplitude_godot::editor
