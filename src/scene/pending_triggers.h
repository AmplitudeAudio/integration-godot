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

#include <algorithm>
#include <cstddef>
#include <utility>
#include <vector>

namespace amplitude_godot {

/// The triggers an event node accepted while the engine was not running, in the order they were requested.
/// SDK-free and Godot-free, so it is unit-tested on its own. Not thread-safe: main thread only.
template <class Handle>
class PendingTriggers {
public:
	void enqueue(Handle h) { m_items.push_back(std::move(h)); }

	/// Drops h when it is queued.
	void cancel(const Handle &h) {
		m_items.erase(std::remove(m_items.begin(), m_items.end(), h), m_items.end());
	}

	bool contains(const Handle &h) const {
		return std::find(m_items.begin(), m_items.end(), h) != m_items.end();
	}

	/// Empties the queue and returns what it held, in enqueue order.
	std::vector<Handle> take_all() {
		std::vector<Handle> result;
		result.swap(m_items);
		return result;
	}

	size_t size() const { return m_items.size(); }

private:
	std::vector<Handle> m_items;
};

} // namespace amplitude_godot
