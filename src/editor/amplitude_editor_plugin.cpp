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

#include "scene/amplitude_emitter.h"

#include <godot_cpp/classes/editor_interface.hpp>
#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/core/memory.hpp>
#include <godot_cpp/variant/callable_method_pointer.hpp>

using namespace godot;

namespace amplitude_godot::editor {

void AmplitudeEditorPlugin::_bind_methods() {
	ClassDB::bind_method(D_METHOD("_refresh_gizmos"), &AmplitudeEditorPlugin::_refresh_gizmos);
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

void AmplitudeEditorPlugin::_enter_tree() {
	timer_ = memnew(Timer);
	add_child(timer_);
	watcher_ = memnew(AmplitudeProjectWatcher);
	watcher_->start(timer_);
	inspector_.instantiate();
	add_inspector_plugin(inspector_);
	add_gizmo(emitter_gizmo_);
	add_gizmo(room_gizmo_);
	add_gizmo(environment_gizmo_);
	add_gizmo(instance_gizmo_);
	watcher_->connect("changed", callable_mp(this, &AmplitudeEditorPlugin::_refresh_gizmos));
}

void AmplitudeEditorPlugin::_exit_tree() {
	if (watcher_ != nullptr) {
		watcher_->disconnect("changed", callable_mp(this, &AmplitudeEditorPlugin::_refresh_gizmos));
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
