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

#include "runtime/main_thread_queue.h"

#include <utility>

namespace amplitude_godot {

void MainThreadQueue::post(std::function<void()> fn) {
	std::lock_guard<std::mutex> lock(m_mutex);
	m_callbacks.push_back(std::move(fn));
}

size_t MainThreadQueue::drain(const std::function<bool()> &should_continue) {
	std::vector<std::function<void()>> batch;
	{
		std::lock_guard<std::mutex> lock(m_mutex);
		batch.swap(m_callbacks);
	}

	// Run outside the lock so callbacks may call post() without deadlocking.
	size_t executed = 0;
	for (auto &fn : batch) {
		if (should_continue && !should_continue()) {
			break;
		}
		fn();
		++executed;
	}

	return executed;
}

void MainThreadQueue::clear() {
	std::vector<std::function<void()>> dropped;
	{
		std::lock_guard<std::mutex> lock(m_mutex);
		dropped.swap(m_callbacks);
	}
}

size_t MainThreadQueue::pending() const {
	std::lock_guard<std::mutex> lock(m_mutex);
	return m_callbacks.size();
}

} // namespace amplitude_godot
