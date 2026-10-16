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


#include "runtime/amplitude_runtime.h"

#include "amplitude.h"
#include "core/amplitude_settings.h"
#include "runtime/amplitude_service.h"

#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/os.hpp>
#include <godot_cpp/classes/time.hpp>
#include <godot_cpp/variant/packed_string_array.hpp>

using amplitude_godot::AmplitudeService;

namespace godot {

namespace {
constexpr const char *kNoAutostartFlag = "--no-amplitude-autostart";

bool autostart_disabled_by_command_line() {
	return OS::get_singleton()->get_cmdline_user_args().has(kNoAutostartFlag);
}
} // namespace

void AmplitudeRuntimeNode::_bind_methods() {}

void AmplitudeRuntimeNode::_ready() {
	if (Engine::get_singleton()->is_editor_hint()) {
		return;
	}
	set_process_mode(PROCESS_MODE_ALWAYS);
	set_process(true);
	_last_ticks_usec = Time::get_singleton()->get_ticks_usec();

	if (AmplitudeSettings::read().autostart && !autostart_disabled_by_command_line()) {
		if (Amplitude *amplitude = Amplitude::get_singleton()) {
			amplitude->start();
		}
	}
}

void AmplitudeRuntimeNode::_process(double p_delta) {
	(void)p_delta; // The engine is driven by unscaled wall-clock time, not the SceneTree time scale.
	const uint64_t now = Time::get_singleton()->get_ticks_usec();
	const double delta = static_cast<double>(now - _last_ticks_usec) / 1000000.0;
	_last_ticks_usec = now;
	AmplitudeService::get().tick(delta);
}

void AmplitudeRuntimeNode::_exit_tree() {
	if (Amplitude *amplitude = Amplitude::get_singleton()) {
		amplitude->stop();
	}
}

void AmplitudeRuntimeNode::suspend() {
	Amplitude *amplitude = Amplitude::get_singleton();
	if (amplitude != nullptr && amplitude->is_running() && !amplitude->is_paused()) {
		amplitude->pause(true);
		_suspended_by_runtime = true;
	}
}

void AmplitudeRuntimeNode::resume() {
	if (_suspended_by_runtime) {
		_suspended_by_runtime = false;
		if (Amplitude *amplitude = Amplitude::get_singleton()) {
			if (amplitude->is_running()) {
				amplitude->pause(false);
			}
		}
	}
}

void AmplitudeRuntimeNode::_notification(int p_what) {
	switch (p_what) {
		case NOTIFICATION_APPLICATION_FOCUS_OUT:
			if (AmplitudeSettings::read().suspend_on_focus_loss) {
				suspend();
			}
			break;
		case NOTIFICATION_APPLICATION_FOCUS_IN:
			resume();
			break;
		case NOTIFICATION_APPLICATION_PAUSED:
			suspend();
			break;
		case NOTIFICATION_APPLICATION_RESUMED:
			resume();
			break;
		case NOTIFICATION_WM_CLOSE_REQUEST:
			if (Amplitude *amplitude = Amplitude::get_singleton()) {
				amplitude->stop();
			}
			break;
		default:
			break;
	}
}

} // namespace godot
