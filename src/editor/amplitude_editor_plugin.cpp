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

#include <godot_cpp/core/memory.hpp>

using namespace godot;

namespace amplitude_godot::editor {

void AmplitudeEditorPlugin::_enter_tree() {
	timer_ = memnew(Timer);
	add_child(timer_);
	watcher_ = memnew(AmplitudeProjectWatcher);
	watcher_->start(timer_);
	inspector_.instantiate();
	add_inspector_plugin(inspector_);
}

void AmplitudeEditorPlugin::_exit_tree() {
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
