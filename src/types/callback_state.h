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

#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <unordered_map>

namespace amplitude_godot {

/// Link between an SDK callback (any thread) and a Godot object (main thread).
///
/// The SDK cannot unregister callbacks, so the callback only carries a token (see CallbackRegistry),
/// never a pointer. The owner keeps the shared_ptr; posted tasks hold a weak_ptr and call deliver()
/// on the main thread. attach(), detach(), deliver() and attached() are main-thread only.
class CallbackState {
public:
	using Sink = std::function<void(int event_code)>;

	/// `session` is the engine session the state was created in.
	explicit CallbackState(uint64_t session = 0) :
			m_session(session) {}

	void attach(Sink sink);
	/// Later deliveries are dropped.
	void detach();
	/// Calls the sink when attached. The sink may detach the state.
	void deliver(int event_code);
	bool attached() const;
	uint64_t session() const;

private:
	Sink m_sink;
	uint64_t m_session;
};

/// Thread-safe map from the token handed to the SDK to the live state. A destroyed state is
/// never dereferenced: lookups yield an expired weak_ptr. Tokens are never reused.
class CallbackRegistry {
public:
	/// Returns the token that identifies `state` in callbacks.
	uint64_t add(const std::shared_ptr<CallbackState> &state);
	void remove(uint64_t token);
	/// Safe from any thread. Returns an empty weak_ptr when the token is unknown.
	std::weak_ptr<CallbackState> find(uint64_t token) const;
	size_t size() const;

private:
	mutable std::mutex m_mutex;
	std::unordered_map<uint64_t, std::weak_ptr<CallbackState>> m_states;
	uint64_t m_next_token = 1;
};

} // namespace amplitude_godot
