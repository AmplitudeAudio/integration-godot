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

#include <cstddef>
#include <functional>
#include <mutex>
#include <vector>

namespace amplitude_godot {

/// Thread-safe queue of callbacks that are run later on the owning (main) thread.
///
/// Any thread may call post(). Only the owning thread should call drain().
/// Callbacks posted while drain() is running are kept for the next drain().
class MainThreadQueue {
public:
	MainThreadQueue() = default;
	MainThreadQueue(const MainThreadQueue &) = delete;
	MainThreadQueue &operator=(const MainThreadQueue &) = delete;

	/// Enqueue a callback to be run by the next drain().
	void post(std::function<void()> fn);

	/// Run all callbacks queued before this call, in post order.
	/// Returns the number of callbacks that were run.
	/// When `should_continue` is given it is checked before each callback; once it returns false the
	/// remaining callbacks of this batch are discarded. Returns the number of callbacks that were run.
	size_t drain(const std::function<bool()> &should_continue = nullptr);

	/// Drop every pending callback.
	void clear();

	/// Number of callbacks waiting for the next drain().
	size_t pending() const;

private:
	mutable std::mutex m_mutex;
	std::vector<std::function<void()>> m_callbacks;
};

} // namespace amplitude_godot
