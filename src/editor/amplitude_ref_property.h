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

#include "editor_model/picker_model.h"

#include <godot_cpp/classes/button.hpp>
#include <godot_cpp/classes/editor_property.hpp>
#include <godot_cpp/classes/item_list.hpp>
#include <godot_cpp/classes/line_edit.hpp>
#include <godot_cpp/classes/popup_panel.hpp>

#include <algorithm>
#include <optional>
#include <string>
#include <vector>

namespace amplitude_godot::editor {

/// The Inspector control for one Amplitude*Ref property: a button showing the picked asset that opens a filterable list.
/// A switch reference gets a second row for the state. Picking always emits a new resource so the inspector records undo.
class AmplitudeRefProperty : public godot::EditorProperty {
	GDCLASS(AmplitudeRefProperty, godot::EditorProperty)

public:
	AmplitudeRefProperty();

	/// p_class_name is the hinted class, used to create a reference when the property is null.
	void setup(editor_model::RefKind p_kind, const godot::String &p_class_name);

	void _update_property() override;
	void _enter_tree() override;
	void _exit_tree() override;

	void _on_main_pressed();
	void _on_state_pressed();
	void _on_clear_pressed();
	void _on_edit_pressed();
	void _on_filter_changed(const godot::String &p_text);
	void _on_item_selected(int64_t p_index);
	void _on_index_changed();

protected:
	static void _bind_methods();

private:
	enum class Target { Main,
						State };

	godot::Ref<godot::Resource> current_ref() const;
	godot::Ref<godot::Resource> editable_copy() const;
	void apply_main(const editor_model::PickerEntry *p_entry);
	void apply_state(const editor_model::PickerEntry *p_entry);
	void open_popup(Target p_target, godot::Button *p_anchor);
	void fill_list();
	void show_label(godot::Button *p_button, const std::string &p_label, const std::string &p_tooltip);

	std::vector<editor_model::PickerEntry> entries_for(Target p_target) const;

	editor_model::RefKind kind_ = editor_model::RefKind::SoundObject;
	godot::String class_name_;
	Target target_ = Target::Main;
	std::vector<editor_model::PickerEntry> popup_entries_;

	godot::Button *main_button_ = nullptr;
	godot::Button *clear_button_ = nullptr;
	godot::Button *edit_button_ = nullptr;
	godot::Button *state_button_ = nullptr;
	godot::Control *state_row_ = nullptr;
	godot::PopupPanel *popup_ = nullptr;
	godot::LineEdit *filter_ = nullptr;
	godot::ItemList *list_ = nullptr;
};

} // namespace amplitude_godot::editor
