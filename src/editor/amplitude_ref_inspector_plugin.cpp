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

#include "editor/amplitude_ref_inspector_plugin.h"

#include "editor/amplitude_ref_property.h"
#include "editor_model/picker_model.h"

#include <godot_cpp/core/memory.hpp>

using namespace godot;

namespace amplitude_godot::editor {

bool AmplitudeRefInspectorPlugin::_can_handle(Object *p_object) const {
	return true;
}

bool AmplitudeRefInspectorPlugin::_parse_property(Object *p_object, Variant::Type p_type, const String &p_name, PropertyHint p_hint_type, const String &p_hint_string, BitField<PropertyUsageFlags> p_usage_flags, bool p_wide) {
	if (p_type != Variant::OBJECT || p_hint_type != PROPERTY_HINT_RESOURCE_TYPE) {
		return false;
	}

	const std::optional<editor_model::RefKind> kind = editor_model::ref_kind_for_class(p_hint_string.utf8().get_data());
	if (!kind.has_value()) {
		return false;
	}

	AmplitudeRefProperty *property = memnew(AmplitudeRefProperty);
	property->setup(*kind, p_hint_string);
	add_property_editor(p_name, property);
	return true;
}

} // namespace amplitude_godot::editor
