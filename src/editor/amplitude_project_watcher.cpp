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

#include "editor/amplitude_project_watcher.h"

#include "core/amplitude_settings.h"
#include "editor/project_index_loader.h"

#include <godot_cpp/classes/editor_file_system.hpp>
#include <godot_cpp/classes/editor_interface.hpp>
#include <godot_cpp/classes/file_access.hpp>
#include <godot_cpp/classes/project_settings.hpp>
#include <godot_cpp/classes/time.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/core/error_macros.hpp>
#include <godot_cpp/variant/callable.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

#include <algorithm>

using namespace godot;

namespace amplitude_godot::editor {

namespace {
constexpr double scan_interval_s = 1.0;
constexpr double timer_interval_s = 0.1;
} // namespace

AmplitudeProjectWatcher *AmplitudeProjectWatcher::singleton_ = nullptr;

AmplitudeProjectWatcher::AmplitudeProjectWatcher() {
	singleton_ = this;
}

AmplitudeProjectWatcher::~AmplitudeProjectWatcher() {
	stop();
	if (singleton_ == this) {
		singleton_ = nullptr;
	}
}

void AmplitudeProjectWatcher::_bind_methods() {
	ClassDB::bind_method(D_METHOD("_tick"), &AmplitudeProjectWatcher::_tick);
	ClassDB::bind_method(D_METHOD("_poke"), &AmplitudeProjectWatcher::_poke);
	ClassDB::bind_method(D_METHOD("_on_settings_changed"), &AmplitudeProjectWatcher::_on_settings_changed);
	ADD_SIGNAL(MethodInfo("changed"));
}

double AmplitudeProjectWatcher::now_s() {
	return static_cast<double>(Time::get_singleton()->get_ticks_msec()) / 1000.0;
}

String AmplitudeProjectWatcher::sources_path() const {
	return String::utf8(AmplitudeSettings::read().sources_path.c_str());
}

void AmplitudeProjectWatcher::start(Timer *p_timer) {
	timer_ = p_timer;
	if (timer_ != nullptr) {
		timer_->set_wait_time(timer_interval_s);
		timer_->connect("timeout", Callable(this, "_tick"));
		timer_->start();
	}

	EditorInterface *editor = EditorInterface::get_singleton();
	EditorFileSystem *file_system = editor != nullptr ? editor->get_resource_filesystem() : nullptr;
	if (file_system != nullptr) {
		file_system->connect("filesystem_changed", Callable(this, "_poke"));
	}
	ProjectSettings::get_singleton()->connect("settings_changed", Callable(this, "_on_settings_changed"));
}

void AmplitudeProjectWatcher::stop() {
	if (timer_ != nullptr && timer_->is_connected("timeout", Callable(this, "_tick"))) {
		timer_->disconnect("timeout", Callable(this, "_tick"));
	}
	timer_ = nullptr;

	EditorInterface *editor = EditorInterface::get_singleton();
	EditorFileSystem *file_system = editor != nullptr ? editor->get_resource_filesystem() : nullptr;
	if (file_system != nullptr && file_system->is_connected("filesystem_changed", Callable(this, "_poke"))) {
		file_system->disconnect("filesystem_changed", Callable(this, "_poke"));
	}
	ProjectSettings *settings = ProjectSettings::get_singleton();
	if (settings != nullptr && settings->is_connected("settings_changed", Callable(this, "_on_settings_changed"))) {
		settings->disconnect("settings_changed", Callable(this, "_on_settings_changed"));
	}
}

const editor_model::ProjectIndex &AmplitudeProjectWatcher::index() {
	if (!built_) {
		rebuild();
	}
	return index_;
}

std::string AmplitudeProjectWatcher::compute_signature(const String &p_path) const {
	const std::vector<String> files = list_source_files(p_path);
	uint64_t newest = 0;
	uint64_t total_size = 0;
	for (const String &relative : files) {
		const String full = p_path.path_join(relative);
		newest = std::max(newest, FileAccess::get_modified_time(full));
		Ref<FileAccess> file = FileAccess::open(full, FileAccess::READ);
		if (file.is_valid()) {
			total_size += file->get_length();
		}
	}
	return std::to_string(files.size()) + ":" + std::to_string(newest) + ":" + std::to_string(total_size);
}

void AmplitudeProjectWatcher::_poke() {
	debouncer_.poke(now_s());
}

void AmplitudeProjectWatcher::_on_settings_changed() {
	if (sources_path() != last_path_) {
		_poke();
	}
}

void AmplitudeProjectWatcher::_tick() {
	const double now = now_s();
	if (now - last_scan_s_ >= scan_interval_s) {
		last_scan_s_ = now;
		const std::string signature = compute_signature(sources_path());
		if (signature != last_signature_) {
			last_signature_ = signature;
			debouncer_.poke(now);
		}
	}
	if (debouncer_.consume_if_due(now)) {
		rebuild();
		emit_signal("changed");
	}
}

void AmplitudeProjectWatcher::rebuild() {
	last_path_ = sources_path();
	last_signature_ = compute_signature(last_path_);
	index_ = load_project_index(last_path_);
	built_ = true;
	warn_about_errors();
}

void AmplitudeProjectWatcher::warn_about_errors() {
	const std::vector<std::string> &errors = index_.errors();
	if (errors.empty() || errors == last_errors_) {
		last_errors_ = errors;
		return;
	}
	last_errors_ = errors;

	String paths;
	for (size_t i = 0; i < errors.size(); ++i) {
		const size_t colon = errors[i].find(": ");
		const std::string path = colon == std::string::npos ? errors[i] : errors[i].substr(0, colon);
		paths += (i == 0 ? String() : String(", ")) + String::utf8(path.c_str());
	}
	UtilityFunctions::push_warning(String("[Amplitude] project index: ") + String::num_int64(static_cast<int64_t>(errors.size())) + " file(s) failed to parse: " + paths);
}

} // namespace amplitude_godot::editor
