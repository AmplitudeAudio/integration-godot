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

#include "types/callback_state.h"

#include <utility>

namespace amplitude_godot {

void CallbackState::attach(Sink sink) {
	m_sink = std::move(sink);
}

void CallbackState::detach() {
	m_sink = nullptr;
}

void CallbackState::deliver(int event_code) {
	if (!m_sink) {
		return;
	}
	const Sink sink = m_sink; // the sink may detach this state while running
	sink(event_code);
}

bool CallbackState::attached() const {
	return static_cast<bool>(m_sink);
}

uint64_t CallbackState::session() const {
	return m_session;
}

uint64_t CallbackRegistry::add(const std::shared_ptr<CallbackState> &state) {
	std::lock_guard<std::mutex> lock(m_mutex);
	const uint64_t token = m_next_token++;
	m_states.emplace(token, state);
	return token;
}

void CallbackRegistry::remove(uint64_t token) {
	std::lock_guard<std::mutex> lock(m_mutex);
	m_states.erase(token);
}

std::weak_ptr<CallbackState> CallbackRegistry::find(uint64_t token) const {
	std::lock_guard<std::mutex> lock(m_mutex);
	const auto it = m_states.find(token);
	return it == m_states.end() ? std::weak_ptr<CallbackState>() : it->second;
}

size_t CallbackRegistry::size() const {
	std::lock_guard<std::mutex> lock(m_mutex);
	return m_states.size();
}

} // namespace amplitude_godot
