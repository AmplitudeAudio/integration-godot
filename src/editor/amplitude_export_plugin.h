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

#include <godot_cpp/classes/editor_export_plugin.hpp>

namespace amplitude_godot::editor {

/// Ships the built Amplitude project (loose or as an .ampk), the plugin search folders and the codec plugins with
/// exported games. Every failure is one push_error and stops adding Amplitude files (Godot 4.3 export plugins cannot
/// fail an export).
class AmplitudeExportPlugin : public godot::EditorExportPlugin {
	GDCLASS(AmplitudeExportPlugin, godot::EditorExportPlugin)

public:
	godot::String _get_name() const override;
	void _export_begin(const godot::PackedStringArray &p_features, bool p_is_debug, const godot::String &p_path, uint32_t p_flags) override;
	void _export_file(const godot::String &p_path, const godot::String &p_type, const godot::PackedStringArray &p_features) override;

protected:
	static void _bind_methods() {}
};

} // namespace amplitude_godot::editor
