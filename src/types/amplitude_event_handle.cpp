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

#include "types/amplitude_event_handle.h"

#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

namespace am = SparkyStudios::Audio::Amplitude;
using amplitude_godot::AmplitudeService;
using amplitude_godot::CallbackState;

namespace godot {

namespace {
constexpr int kFinished = 0;
constexpr int kAborted = 1;
} // namespace

void AmplitudeEventHandle::_bind_methods() {
	ClassDB::bind_method(D_METHOD("cancel"), &AmplitudeEventHandle::cancel);
	ClassDB::bind_method(D_METHOD("is_running"), &AmplitudeEventHandle::is_running);
	ADD_SIGNAL(MethodInfo("finished", PropertyInfo(Variant::BOOL, "aborted")));
}

AmplitudeEventHandle::AmplitudeEventHandle() {
	// The SDK event instance must not outlive the engine: on_engine_stopping() drops it.
	AmplitudeService::get().register_client(this);
}

AmplitudeEventHandle::~AmplitudeEventHandle() {
	AmplitudeService::get().unregister_client(this);
	release_state();
}

void AmplitudeEventHandle::release_state() {
	if (_state != nullptr) {
		_state->detach();
		AmplitudeService::get().callbacks().remove(_token);
		_state.reset();
	}
}

Ref<AmplitudeEventHandle> AmplitudeEventHandle::wrap(const am::EventCanceler &canceler) {
	if (!AmplitudeService::get().is_running() || !canceler.Valid()) {
		return Ref<AmplitudeEventHandle>();
	}
	Ref<AmplitudeEventHandle> handle;
	handle.instantiate();
	handle->bind(canceler);
	return handle;
}

Ref<AmplitudeEventHandle> AmplitudeEventHandle::pending() {
	Ref<AmplitudeEventHandle> handle;
	handle.instantiate();
	handle->_pending = true;
	return handle;
}

void AmplitudeEventHandle::bind(const am::EventCanceler &canceler) {
	AmplitudeService &service = AmplitudeService::get();
	if (_bound || _finished || _cancelled_pending) {
		return;
	}
	if (!service.is_running() || !canceler.Valid()) {
		// Nothing to wait for: do not leave the handle pending forever.
		_pending = false;
		finish(true);
		return;
	}
	_bound = true;
	_pending = false;
	_canceler = canceler;
	_session = service.session();
	release_state();
	_state = std::make_shared<CallbackState>(_session);
	_token = service.callbacks().add(_state);
	AmplitudeEventHandle *raw = this;
	_state->attach([raw](int code) { raw->on_event(code); });

	// OnFinish keeps a single callback and cannot be unregistered: it only carries the token.
	const uint64_t token = _token;
	canceler.GetEvent()->OnFinish([token](bool aborted) {
		AmplitudeService::get().post_callback(token, aborted ? kAborted : kFinished);
	});
}

bool AmplitudeEventHandle::is_cancelled_pending() const {
	return _cancelled_pending;
}

void AmplitudeEventHandle::on_engine_stopping() {
	const bool abort = _bound && !_finished;
	_canceler = am::EventCanceler();
	release_state();
	// The event dies with the engine and its callback will never arrive: report the abort now. A handle that
	// is still pending (not bound) stays pending: its owner binds it after the next start.
	if (abort) {
		finish(true);
	}
}

void AmplitudeEventHandle::on_event(int code) {
	finish(code == kAborted);
}

void AmplitudeEventHandle::finish(bool aborted) {
	if (_finished) {
		return;
	}
	_finished = true;
	// A handler may drop the last reference while the signal is being emitted.
	const Ref<AmplitudeEventHandle> self(this);
	emit_signal("finished", aborted);
}

bool AmplitudeEventHandle::check() const {
	const AmplitudeService &service = AmplitudeService::get();
	if (service.is_running() && _session == service.session() && _canceler.Valid()) {
		return true;
	}
	if (!_warned) {
		_warned = true;
		UtilityFunctions::push_warning("[Amplitude] AmplitudeEventHandle used after the event ended or the engine stopped");
	}
	return false;
}

void AmplitudeEventHandle::cancel() {
	if (_finished || _aborting) {
		return;
	}
	if (_pending) {
		_cancelled_pending = true;
		finish(true);
		return;
	}
	if (check()) {
		// Abort() reports finished(aborted) through the callback.
		_aborting = true;
		_canceler.Cancel();
	}
}

bool AmplitudeEventHandle::is_active() const {
	const AmplitudeService &service = AmplitudeService::get();
	if (_finished || _pending || _aborting || !service.is_running() || _session != service.session() || !_canceler.Valid()) {
		return false;
	}
	const std::shared_ptr<am::EventInstance> event = _canceler.GetEvent();
	return event != nullptr && event->IsRunning();
}

bool AmplitudeEventHandle::is_done() const {
	return _finished || _aborting;
}

bool AmplitudeEventHandle::is_running() const {
	if (_finished || _pending || !check()) {
		return false;
	}
	const std::shared_ptr<am::EventInstance> event = _canceler.GetEvent();
	return event != nullptr && event->IsRunning();
}

} // namespace godot
