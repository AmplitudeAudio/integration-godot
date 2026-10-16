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

#include "runtime/amplitude_service.h"
#include "types/callback_state.h"

#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/classes/ref_counted.hpp>

#include <SparkyStudios/Audio/Amplitude/Amplitude.h>

#include <cstdint>
#include <memory>

namespace godot {

/// Script handle to a triggered event. "finished" fires once, on the main thread, with
/// aborted=true when the event was cancelled. A handle can be created "pending" (the event cannot
/// be triggered yet) and bound to the SDK event later.
///
/// The handle owns EventInstance::OnFinish, which is a single slot: other code must listen to the
/// handle's "finished" signal instead of registering its own OnFinish callback.
class AmplitudeEventHandle : public RefCounted, public amplitude_godot::AmplitudeService::Client {
	GDCLASS(AmplitudeEventHandle, RefCounted);

	SparkyStudios::Audio::Amplitude::EventCanceler _canceler;
	uint64_t _session = 0;
	std::shared_ptr<amplitude_godot::CallbackState> _state;
	uint64_t _token = 0;
	bool _pending = false;
	bool _bound = false;
	bool _cancelled_pending = false;
	bool _finished = false;
	/// cancel() aborted the event; its finished(aborted) callback is still on its way.
	bool _aborting = false;
	mutable bool _warned = false;

	bool check() const;
	void on_event(int code);
	void finish(bool aborted);
	void release_state();

protected:
	static void _bind_methods();

public:
	AmplitudeEventHandle();
	~AmplitudeEventHandle() override;

	/// A handle bound to a triggered event. Null when the canceler is invalid or the engine is stopped.
	static Ref<AmplitudeEventHandle> wrap(const SparkyStudios::Audio::Amplitude::EventCanceler &canceler);
	/// A handle for an event that will be bound later with bind().
	static Ref<AmplitudeEventHandle> pending();

	/// Binds a pending handle to the triggered event.
	void bind(const SparkyStudios::Audio::Amplitude::EventCanceler &canceler);
	/// True when cancel() was called while the handle was still pending: the owner must not fire the event.
	bool is_cancelled_pending() const;

	void cancel();
	bool is_running() const;
	/// Quiet internal query: the event is bound, not finished, not cancelled and still running. Unlike
	/// is_running() it never warns, so owners can poll their handles.
	bool is_active() const;
	/// The handle ended (finished) or was cancelled, and will not run anymore.
	bool is_done() const;

	// AmplitudeService::Client
	void on_engine_started() override {}
	void on_engine_stopping() override;
};

} // namespace godot
