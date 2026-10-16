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
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

namespace amplitude_godot {

enum class BankState { Pending, Loaded };

/// Engine operations used by BankRegistry. Empty callbacks are never invoked.
struct BankCallbacks {
	/// Loads a bank file and returns its id, or nullopt on failure.
	std::function<std::optional<uint64_t>(const std::string &file)> load;
	std::function<void(uint64_t id)> unload;
	std::function<void()> start_load_sound_files;
	std::function<bool()> try_finalize_load_sound_files;
};

/// Reference-counted registry of loaded banks. Not thread-safe; use from the main thread.
class BankRegistry {
public:
	explicit BankRegistry(BankCallbacks cb);

	/// Loads a bank, or bumps its ref count if already known. on_loaded fires once the bank
	/// is Loaded (immediately if it already is). Returns false if the engine load fails.
	bool load(const std::string &file, std::function<void(const std::string &)> on_loaded = {});

	/// Drops one reference; unloads the bank at zero. No-op for unknown banks.
	void unload(const std::string &file);

	/// Finalizes pending banks when the engine reports sound files are ready, then fires waiters.
	void update();

	/// Unloads every bank once, ignoring ref counts and without firing waiters.
	void unload_all();

	bool is_loaded(const std::string &file) const;
	bool has_pending() const;
	int ref_count(const std::string &file) const;

private:
	struct Entry {
		int refs = 0;
		uint64_t id = 0;
		BankState state = BankState::Pending;
		std::vector<std::function<void(const std::string &)>> waiters;
	};

	BankCallbacks m_cb;
	std::unordered_map<std::string, Entry> m_banks;
};

} // namespace amplitude_godot
