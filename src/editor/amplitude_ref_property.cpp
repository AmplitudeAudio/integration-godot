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

#include "editor/amplitude_ref_property.h"

#include "editor/amplitude_project_watcher.h"
#include "types/amplitude_refs.h"

#include <godot_cpp/classes/h_box_container.hpp>
#include <godot_cpp/classes/label.hpp>
#include <godot_cpp/classes/v_box_container.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/core/memory.hpp>

using namespace godot;

namespace amplitude_godot::editor {

namespace {

constexpr const char *kMissingPrefix = "<missing:";
constexpr const char *kNoneLabel = "<none>";
constexpr int64_t kNoneIndex = -1;
constexpr int kPopupWidth = 320;
constexpr int kPopupHeight = 300;

const editor_model::ProjectIndex &current_index() {
	static const editor_model::ProjectIndex empty = editor_model::ProjectIndex::build({});
	AmplitudeProjectWatcher *watcher = AmplitudeProjectWatcher::get_singleton();
	return watcher != nullptr ? watcher->index() : empty;
}

bool starts_with_missing(const std::string &p_label) {
	return p_label.rfind(kMissingPrefix, 0) == 0;
}

} // namespace

AmplitudeRefProperty::AmplitudeRefProperty() {
	VBoxContainer *root = memnew(VBoxContainer);
	root->set_h_size_flags(SIZE_EXPAND_FILL);
	add_child(root);

	HBoxContainer *main_row = memnew(HBoxContainer);
	root->add_child(main_row);

	main_button_ = memnew(Button);
	main_button_->set_h_size_flags(SIZE_EXPAND_FILL);
	main_button_->set_clip_text(true);
	main_button_->set_text_alignment(HORIZONTAL_ALIGNMENT_LEFT);
	main_button_->connect("pressed", Callable(this, "_on_main_pressed"));
	main_row->add_child(main_button_);
	add_focusable(main_button_);

	clear_button_ = memnew(Button);
	clear_button_->set_text(String::utf8("\xc3\x97"));
	clear_button_->set_tooltip_text("Clear");
	clear_button_->connect("pressed", Callable(this, "_on_clear_pressed"));
	main_row->add_child(clear_button_);

	edit_button_ = memnew(Button);
	edit_button_->set_text("Edit");
	edit_button_->set_tooltip_text("Open the reference resource to edit its raw id and name");
	edit_button_->connect("pressed", Callable(this, "_on_edit_pressed"));
	main_row->add_child(edit_button_);
	add_focusable(edit_button_);

	HBoxContainer *state_row = memnew(HBoxContainer);
	state_row->set_visible(false);
	root->add_child(state_row);
	state_row_ = state_row;

	Label *state_label = memnew(Label);
	state_label->set_text("State");
	state_row->add_child(state_label);

	state_button_ = memnew(Button);
	state_button_->set_h_size_flags(SIZE_EXPAND_FILL);
	state_button_->set_clip_text(true);
	state_button_->set_text_alignment(HORIZONTAL_ALIGNMENT_LEFT);
	state_button_->connect("pressed", Callable(this, "_on_state_pressed"));
	state_row->add_child(state_button_);
	add_focusable(state_button_);

	popup_ = memnew(PopupPanel);
	add_child(popup_);
	VBoxContainer *popup_box = memnew(VBoxContainer);
	popup_->add_child(popup_box);

	filter_ = memnew(LineEdit);
	filter_->set_placeholder("Filter");
	filter_->set_clear_button_enabled(true);
	filter_->connect("text_changed", Callable(this, "_on_filter_changed"));
	popup_box->add_child(filter_);

	list_ = memnew(ItemList);
	list_->set_custom_minimum_size(Vector2(kPopupWidth, kPopupHeight));
	list_->set_v_size_flags(SIZE_EXPAND_FILL);
	list_->connect("item_selected", Callable(this, "_on_item_selected"));
	popup_box->add_child(list_);
}

void AmplitudeRefProperty::_bind_methods() {
	ClassDB::bind_method(D_METHOD("_on_main_pressed"), &AmplitudeRefProperty::_on_main_pressed);
	ClassDB::bind_method(D_METHOD("_on_state_pressed"), &AmplitudeRefProperty::_on_state_pressed);
	ClassDB::bind_method(D_METHOD("_on_clear_pressed"), &AmplitudeRefProperty::_on_clear_pressed);
	ClassDB::bind_method(D_METHOD("_on_edit_pressed"), &AmplitudeRefProperty::_on_edit_pressed);
	ClassDB::bind_method(D_METHOD("_on_filter_changed", "text"), &AmplitudeRefProperty::_on_filter_changed);
	ClassDB::bind_method(D_METHOD("_on_item_selected", "index"), &AmplitudeRefProperty::_on_item_selected);
	ClassDB::bind_method(D_METHOD("_on_index_changed"), &AmplitudeRefProperty::_on_index_changed);
}

void AmplitudeRefProperty::setup(editor_model::RefKind p_kind, const String &p_class_name) {
	kind_ = p_kind;
	class_name_ = p_class_name;
	state_row_->set_visible(p_kind == editor_model::RefKind::Switch);
}

void AmplitudeRefProperty::_enter_tree() {
	AmplitudeProjectWatcher *watcher = AmplitudeProjectWatcher::get_singleton();
	if (watcher != nullptr && !watcher->is_connected("changed", Callable(this, "_on_index_changed"))) {
		watcher->connect("changed", Callable(this, "_on_index_changed"));
	}
}

void AmplitudeRefProperty::_exit_tree() {
	AmplitudeProjectWatcher *watcher = AmplitudeProjectWatcher::get_singleton();
	if (watcher != nullptr && watcher->is_connected("changed", Callable(this, "_on_index_changed"))) {
		watcher->disconnect("changed", Callable(this, "_on_index_changed"));
	}
}

void AmplitudeRefProperty::_on_index_changed() {
	update_property();
}

Ref<Resource> AmplitudeRefProperty::current_ref() const {
	Object *object = const_cast<AmplitudeRefProperty *>(this)->get_edited_object();
	if (object == nullptr) {
		return Ref<Resource>();
	}
	return object->get(get_edited_property());
}

Ref<Resource> AmplitudeRefProperty::editable_copy() const {
	Ref<Resource> current = current_ref();
	if (current.is_valid()) {
		return current->duplicate();
	}
	return ClassDB::instantiate(class_name_);
}

void AmplitudeRefProperty::show_label(Button *p_button, const std::string &p_label, const std::string &p_tooltip) {
	p_button->set_text(p_label.empty() ? String(kNoneLabel) : String::utf8(p_label.c_str()));
	p_button->set_tooltip_text(String::utf8(p_tooltip.c_str()));
	if (starts_with_missing(p_label)) {
		p_button->add_theme_color_override("font_color", get_theme_color("warning_color", "Editor"));
	} else {
		p_button->remove_theme_color_override("font_color");
	}
}

void AmplitudeRefProperty::_update_property() {
	Ref<AmplitudeRef> ref = current_ref();
	const uint64_t id = ref.is_valid() ? static_cast<uint64_t>(ref->get_id()) : 0;
	String file;
	Ref<AmplitudeSoundBankRef> bank = ref;
	if (bank.is_valid()) {
		file = bank->get_file();
	}

	const editor_model::ProjectIndex &index = current_index();
	const std::vector<editor_model::PickerEntry> entries = editor_model::picker_entries(index, kind_);
	const std::string label = editor_model::display_label(entries, id, file.utf8().get_data());

	std::string tooltip;
	for (const editor_model::PickerEntry &entry : entries) {
		if ((id != 0 && entry.id == id) || (id == 0 && !file.is_empty() && entry.bank_file == file.utf8().get_data())) {
			tooltip = entry.tooltip;
			break;
		}
	}
	show_label(main_button_, label, tooltip);
	clear_button_->set_visible(id != 0 || !file.is_empty());

	if (kind_ == editor_model::RefKind::Switch) {
		Ref<AmplitudeSwitchRef> switch_ref = ref;
		const uint64_t state_id = switch_ref.is_valid() ? static_cast<uint64_t>(switch_ref->get_state_id()) : 0;
		show_label(state_button_, editor_model::state_display_label(index, id, state_id), "");
		state_button_->set_disabled(id == 0);
	}
}

std::vector<editor_model::PickerEntry> AmplitudeRefProperty::entries_for(Target p_target) const {
	const editor_model::ProjectIndex &index = current_index();
	if (p_target == Target::State) {
		Ref<AmplitudeRef> ref = current_ref();
		const uint64_t switch_id = ref.is_valid() ? static_cast<uint64_t>(ref->get_id()) : 0;
		return editor_model::switch_state_entries(index, switch_id);
	}
	return editor_model::picker_entries(index, kind_);
}

void AmplitudeRefProperty::open_popup(Target p_target, Button *p_anchor) {
	target_ = p_target;
	popup_entries_ = entries_for(p_target);
	filter_->set_text("");
	fill_list();

	const Vector2i position = Vector2i(p_anchor->get_screen_position()) + Vector2i(0, static_cast<int>(p_anchor->get_size().y));
	const int width = std::max(kPopupWidth, static_cast<int>(p_anchor->get_size().x));
	popup_->popup(Rect2i(position, Vector2i(width, kPopupHeight)));
	filter_->grab_focus();
}

void AmplitudeRefProperty::fill_list() {
	list_->clear();

	if (popup_entries_.empty() && target_ == Target::Main) {
		const int item = list_->add_item(editor_model::kEmptyIndexHint);
		list_->set_item_disabled(item, true);
		list_->set_item_selectable(item, false);
		return;
	}

	Ref<AmplitudeRef> ref = current_ref();
	uint64_t selected_id = 0;
	String selected_file;
	if (ref.is_valid()) {
		selected_id = static_cast<uint64_t>(ref->get_id());
		Ref<AmplitudeSoundBankRef> bank = ref;
		if (bank.is_valid()) {
			selected_file = bank->get_file();
		}
		if (target_ == Target::State) {
			Ref<AmplitudeSwitchRef> switch_ref = ref;
			selected_id = switch_ref.is_valid() ? static_cast<uint64_t>(switch_ref->get_state_id()) : 0;
		}
	}

	const int none_item = list_->add_item(kNoneLabel);
	list_->set_item_metadata(none_item, kNoneIndex);
	if (selected_id == 0 && selected_file.is_empty()) {
		list_->select(none_item);
	}

	const std::string filter = filter_->get_text().utf8().get_data();
	for (const size_t entry_index : editor_model::filter_entries(popup_entries_, filter)) {
		const editor_model::PickerEntry &entry = popup_entries_[entry_index];
		const int item = list_->add_item(String::utf8(entry.label.c_str()));
		list_->set_item_tooltip(item, String::utf8(entry.tooltip.c_str()));
		list_->set_item_metadata(item, static_cast<int64_t>(entry_index));
		const bool is_selected = selected_id != 0 ? entry.id == selected_id : (!selected_file.is_empty() && entry.bank_file == selected_file.utf8().get_data());
		if (is_selected) {
			list_->select(item);
		}
	}
}

void AmplitudeRefProperty::_on_main_pressed() {
	open_popup(Target::Main, main_button_);
}

void AmplitudeRefProperty::_on_state_pressed() {
	open_popup(Target::State, state_button_);
}

void AmplitudeRefProperty::_on_filter_changed(const String &p_text) {
	fill_list();
}

void AmplitudeRefProperty::_on_item_selected(int64_t p_index) {
	const int64_t entry_index = static_cast<int64_t>(list_->get_item_metadata(static_cast<int>(p_index)));
	const editor_model::PickerEntry *entry = nullptr;
	if (entry_index >= 0 && static_cast<size_t>(entry_index) < popup_entries_.size()) {
		entry = &popup_entries_[static_cast<size_t>(entry_index)];
	}

	// Copy: applying a pick triggers a refresh that may rebuild the entries behind the pointer.
	const std::optional<editor_model::PickerEntry> picked = entry != nullptr ? std::optional<editor_model::PickerEntry>(*entry) : std::nullopt;
	popup_->hide();
	if (target_ == Target::State) {
		apply_state(picked ? &*picked : nullptr);
	} else {
		apply_main(picked ? &*picked : nullptr);
	}
}

void AmplitudeRefProperty::_on_clear_pressed() {
	apply_main(nullptr);
}

void AmplitudeRefProperty::_on_edit_pressed() {
	Ref<Resource> ref = current_ref();
	if (ref.is_null()) {
		ref = editable_copy();
		if (ref.is_null()) {
			return;
		}
		emit_changed(get_edited_property(), ref);
	}
	emit_signal("resource_selected", String(get_edited_property()), ref);
}

void AmplitudeRefProperty::apply_main(const editor_model::PickerEntry *p_entry) {
	Ref<AmplitudeRef> next = editable_copy();
	if (next.is_null()) {
		return;
	}

	next->set_id(p_entry != nullptr ? static_cast<int64_t>(p_entry->id) : 0);
	next->set_name(p_entry != nullptr ? String::utf8(p_entry->name.c_str()) : String());

	Ref<AmplitudeSoundBankRef> bank = next;
	if (bank.is_valid()) {
		bank->set_file(p_entry != nullptr ? String::utf8(p_entry->bank_file.c_str()) : String());
	}

	Ref<AmplitudeSwitchRef> switch_ref = next;
	if (switch_ref.is_valid()) {
		const uint64_t state_id = editor_model::state_after_switch_change(current_index(), static_cast<uint64_t>(next->get_id()), static_cast<uint64_t>(switch_ref->get_state_id()));
		if (state_id == 0) {
			switch_ref->set_state_id(0);
			switch_ref->set_state_name(String());
		}
	}

	emit_changed(get_edited_property(), next);
}

void AmplitudeRefProperty::apply_state(const editor_model::PickerEntry *p_entry) {
	Ref<AmplitudeSwitchRef> next = editable_copy();
	if (next.is_null()) {
		return;
	}

	next->set_state_id(p_entry != nullptr ? static_cast<int64_t>(p_entry->id) : 0);
	next->set_state_name(p_entry != nullptr ? String::utf8(p_entry->name.c_str()) : String());
	emit_changed(get_edited_property(), next);
}

} // namespace amplitude_godot::editor
