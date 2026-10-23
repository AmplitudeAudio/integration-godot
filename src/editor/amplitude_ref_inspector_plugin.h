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

#include <godot_cpp/classes/editor_inspector_plugin.hpp>

namespace amplitude_godot::editor {

/// Replaces the inline row of every Amplitude*Ref resource property with a searchable picker over the project index.
class AmplitudeRefInspectorPlugin : public godot::EditorInspectorPlugin {
	GDCLASS(AmplitudeRefInspectorPlugin, godot::EditorInspectorPlugin)

public:
	bool _can_handle(godot::Object *p_object) const override;
	bool _parse_property(godot::Object *p_object, godot::Variant::Type p_type, const godot::String &p_name, godot::PropertyHint p_hint_type, const godot::String &p_hint_string, godot::BitField<godot::PropertyUsageFlags> p_usage_flags, bool p_wide) override;

protected:
	static void _bind_methods() {}
};

} // namespace amplitude_godot::editor
