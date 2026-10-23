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

#include "editor/amplitude_editor_plugin.h"

#include "editor/attenuation_dictionary.h"
#include "scene/amplitude_emitter.h"
#include "scene/amplitude_environment.h"
#include "scene/amplitude_room.h"
#include "scene/amplitude_sound_instance.h"

#include <godot_cpp/classes/editor_interface.hpp>
#include <godot_cpp/classes/editor_selection.hpp>
#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/classes/node3d.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/core/memory.hpp>
#include <godot_cpp/variant/callable_method_pointer.hpp>

using namespace godot;

namespace amplitude_godot::editor {

void AmplitudeEditorPlugin::_bind_methods() {
	ClassDB::bind_method(D_METHOD("_refresh_gizmos"), &AmplitudeEditorPlugin::_refresh_gizmos);
	ClassDB::bind_method(D_METHOD("_on_selection_changed"), &AmplitudeEditorPlugin::_on_selection_changed);
	ClassDB::bind_method(D_METHOD("_refresh_selected_emitters"), &AmplitudeEditorPlugin::_refresh_selected_emitters);
}

template <typename T>
void AmplitudeEditorPlugin::add_gizmo(Ref<T> &r_plugin) {
	r_plugin.instantiate();
	add_node_3d_gizmo_plugin(r_plugin);
}

template <typename T>
void AmplitudeEditorPlugin::remove_gizmo(Ref<T> &r_plugin) {
	if (r_plugin.is_valid()) {
		remove_node_3d_gizmo_plugin(r_plugin);
		r_plugin.unref();
	}
}

static void update_emitter_gizmos(Node *p_node) {
	if (auto *emitter = Object::cast_to<AmplitudeEmitter3D>(p_node)) {
		emitter->update_gizmos();
	}
	for (int i = 0; i < p_node->get_child_count(); ++i) {
		update_emitter_gizmos(p_node->get_child(i));
	}
}

void AmplitudeEditorPlugin::_refresh_gizmos() {
	EditorInterface *editor = EditorInterface::get_singleton();
	Node *root = editor != nullptr ? editor->get_edited_scene_root() : nullptr;
	if (root != nullptr) {
		update_emitter_gizmos(root);
	}
}

namespace {

/// Sets the outline state of an Amplitude 2D node; false when p_object is not one.
bool set_outline_selected(Object *p_object, bool p_selected) {
	if (auto *room = Object::cast_to<AmplitudeRoom2D>(p_object)) {
		room->_set_editor_selected(p_selected);
	} else if (auto *environment = Object::cast_to<AmplitudeEnvironment2D>(p_object)) {
		environment->_set_editor_selected(p_selected);
	} else if (auto *instance = Object::cast_to<AmplitudeSoundInstance2D>(p_object)) {
		instance->_set_editor_selected(p_selected);
	} else if (auto *emitter = Object::cast_to<AmplitudeEmitter2D>(p_object)) {
		emitter->_set_editor_selected(p_selected);
		if (p_selected) {
			const auto attenuation = attenuation_for_sound(emitter->get_sound());
			emitter->_set_editor_attenuation(attenuation.has_value() ? attenuation_to_dictionary(*attenuation) : Dictionary());
		}
	} else {
		return false;
	}
	return true;
}

/// Redraws the gizmos of an Amplitude 3D node; false when p_object is not one.
bool update_node_gizmos(Object *p_object) {
	if (auto *node = Object::cast_to<Node3D>(p_object)) {
		if (Object::cast_to<AmplitudeRoom3D>(p_object) != nullptr || Object::cast_to<AmplitudeEnvironment3D>(p_object) != nullptr || Object::cast_to<AmplitudeEmitter3D>(p_object) != nullptr || Object::cast_to<AmplitudeSoundInstance3D>(p_object) != nullptr) {
			node->update_gizmos();
			return true;
		}
	}
	return false;
}

} // namespace

void AmplitudeEditorPlugin::set_outlines_selected(const std::vector<uint64_t> &p_ids, bool p_selected) {
	for (const uint64_t id : p_ids) {
		// A node freed since the last change is gone from ObjectDB.
		Object *object = ObjectDB::get_instance(id);
		if (object != nullptr) {
			set_outline_selected(object, p_selected);
		}
	}
}

void AmplitudeEditorPlugin::_on_selection_changed() {
	set_outlines_selected(outlined_, false);
	outlined_.clear();
	// The 3D gizmos draw their selected state: redraw the nodes that left and joined the selection.
	const std::vector<uint64_t> previous_gizmos = std::move(gizmo_selected_);
	gizmo_selected_.clear();
	for (const uint64_t id : previous_gizmos) {
		update_node_gizmos(ObjectDB::get_instance(id));
	}
	EditorInterface *editor = EditorInterface::get_singleton();
	EditorSelection *selection = editor != nullptr ? editor->get_selection() : nullptr;
	if (selection == nullptr) {
		return;
	}
	const TypedArray<Node> nodes = selection->get_selected_nodes();
	for (int64_t i = 0; i < nodes.size(); ++i) {
		Object *node = nodes[i];
		if (node != nullptr && set_outline_selected(node, true)) {
			outlined_.push_back(node->get_instance_id());
		}
		if (node != nullptr && update_node_gizmos(node)) {
			gizmo_selected_.push_back(node->get_instance_id());
		}
	}
}

void AmplitudeEditorPlugin::_refresh_selected_emitters() {
	for (const uint64_t id : outlined_) {
		auto *emitter = Object::cast_to<AmplitudeEmitter2D>(ObjectDB::get_instance(id));
		if (emitter != nullptr) {
			const auto attenuation = attenuation_for_sound(emitter->get_sound());
			emitter->_set_editor_attenuation(attenuation.has_value() ? attenuation_to_dictionary(*attenuation) : Dictionary());
		}
	}
}

void AmplitudeEditorPlugin::_enter_tree() {
	timer_ = memnew(Timer);
	add_child(timer_);
	watcher_ = memnew(AmplitudeProjectWatcher);
	watcher_->start(timer_);
	inspector_.instantiate();
	add_inspector_plugin(inspector_);
	export_plugin_.instantiate();
	add_export_plugin(export_plugin_);
	add_gizmo(emitter_gizmo_);
	add_gizmo(room_gizmo_);
	add_gizmo(environment_gizmo_);
	add_gizmo(instance_gizmo_);
	watcher_->connect("changed", callable_mp(this, &AmplitudeEditorPlugin::_refresh_gizmos));
	watcher_->connect("changed", callable_mp(this, &AmplitudeEditorPlugin::_refresh_selected_emitters));
	EditorInterface *editor = EditorInterface::get_singleton();
	EditorSelection *selection = editor != nullptr ? editor->get_selection() : nullptr;
	if (selection != nullptr) {
		selection->connect("selection_changed", callable_mp(this, &AmplitudeEditorPlugin::_on_selection_changed));
		selection_connected_ = true;
	}
}

void AmplitudeEditorPlugin::_exit_tree() {
	if (selection_connected_) {
		EditorInterface *editor = EditorInterface::get_singleton();
		EditorSelection *selection = editor != nullptr ? editor->get_selection() : nullptr;
		if (selection != nullptr) {
			selection->disconnect("selection_changed", callable_mp(this, &AmplitudeEditorPlugin::_on_selection_changed));
		}
		selection_connected_ = false;
	}
	set_outlines_selected(outlined_, false);
	outlined_.clear();
	if (watcher_ != nullptr) {
		watcher_->disconnect("changed", callable_mp(this, &AmplitudeEditorPlugin::_refresh_selected_emitters));
		watcher_->disconnect("changed", callable_mp(this, &AmplitudeEditorPlugin::_refresh_gizmos));
	}
	if (export_plugin_.is_valid()) {
		remove_export_plugin(export_plugin_);
		export_plugin_.unref();
	}
	remove_gizmo(instance_gizmo_);
	remove_gizmo(environment_gizmo_);
	remove_gizmo(room_gizmo_);
	remove_gizmo(emitter_gizmo_);
	if (inspector_.is_valid()) {
		remove_inspector_plugin(inspector_);
		inspector_.unref();
	}
	if (watcher_ != nullptr) {
		watcher_->stop();
		memdelete(watcher_);
		watcher_ = nullptr;
	}
	if (timer_ != nullptr) {
		timer_->queue_free();
		timer_ = nullptr;
	}
}

} // namespace amplitude_godot::editor
