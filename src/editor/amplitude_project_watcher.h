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

#include "editor_model/debouncer.h"
#include "editor_model/project_index.h"

#include <godot_cpp/classes/object.hpp>
#include <godot_cpp/classes/timer.hpp>

#include <string>
#include <vector>

namespace amplitude_godot::editor {

/// Keeps a ProjectIndex of the sources folder up to date while the editor runs. Owned by AmplitudeEditorPlugin.
class AmplitudeProjectWatcher : public godot::Object {
	GDCLASS(AmplitudeProjectWatcher, godot::Object)

public:
	/// Null outside the editor.
	static AmplitudeProjectWatcher *get_singleton() { return singleton_; }

	AmplitudeProjectWatcher();
	~AmplitudeProjectWatcher();

	/// Hooks the editor signals and starts p_timer (a child of the plugin) that drives the watcher.
	void start(godot::Timer *p_timer);
	void stop();

	/// Rebuilds lazily on first call.
	const editor_model::ProjectIndex &index();

	void _tick();
	void _poke();
	void _on_settings_changed();

protected:
	static void _bind_methods();

private:
	static AmplitudeProjectWatcher *singleton_;

	static double now_s();
	godot::String sources_path() const;
	std::string compute_signature(const godot::String &p_path) const;
	void rebuild();
	void warn_about_errors();

	editor_model::Debouncer debouncer_{ 0.3 };
	editor_model::ProjectIndex index_;
	bool built_ = false;
	godot::String last_path_;
	std::string last_signature_;
	double last_scan_s_ = 0.0;
	std::vector<std::string> last_errors_;
	godot::Timer *timer_ = nullptr;
};

} // namespace amplitude_godot::editor
