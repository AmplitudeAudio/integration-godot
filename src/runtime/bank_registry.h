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
#include <unordered_set>
#include <vector>

namespace amplitude_godot {

/// Queued: waiting for the in-flight SDK batch to finish before it is sent to the engine.
/// Pending: sent to the engine, its sound files are loading. Loaded: ready.
enum class BankState { Queued, Pending, Loaded };

/// What note_played() remembers. Sounds and events have separate ids.
enum class Playable { Sound, Event };

/// Engine operations used by BankRegistry. Empty callbacks are never invoked.
struct BankCallbacks {
	/// Loads a bank file and returns its id, or nullopt on failure.
	std::function<std::optional<uint64_t>(const std::string &file)> load;
	std::function<void(uint64_t id)> unload;
	std::function<void()> start_load_sound_files;
	std::function<bool()> try_finalize_load_sound_files;
};

/// Reference-counted registry of loaded banks. Not thread-safe; use from the main thread.
///
/// The SDK's StartLoadSoundFiles queues a load task on a worker pool for every bank in its map,
/// and the workers read that map without a lock; LoadSoundBank/UnloadSoundBank/Deinitialize do not
/// wait for the pool. So at most one batch is ever in flight: banks requested meanwhile are Queued
/// and sent when the batch finalizes, and SDK unloads are deferred until it finalizes.
class BankRegistry {
public:
	explicit BankRegistry(BankCallbacks cb);

	/// Loads a bank, or bumps its ref count if already known. on_loaded fires once the bank
	/// is Loaded (immediately if it already is). Returns false if the engine load fails.
	/// While a batch is in flight a new bank is only recorded (Queued) and the engine load happens
	/// from update(); a failure then drops the entry silently. Re-loading a bank whose unload is
	/// deferred cancels that unload.
	bool load(const std::string &file, std::function<void(const std::string &)> on_loaded = {});

	/// Drops one reference; unloads the bank at zero. No-op for unknown banks. A Queued bank is
	/// simply forgotten; with a batch in flight the SDK unload is deferred to update(). Either way
	/// the bank counts as gone (ref_count 0, not loaded) right away.
	void unload(const std::string &file);

	/// Loads several banks with a single StartLoadSoundFiles: load() between begin_batch() and
	/// end_batch() does not start the load; end_batch() starts it once (if any load succeeded and
	/// no other batch is in flight).
	void begin_batch();
	void end_batch();

	/// Finalizes pending banks when the engine reports sound files are ready, then fires waiters.
	void update();

	/// Waits-free helper for teardown: if a batch is in flight, asks the engine whether it finished
	/// (without starting queued banks or firing waiters). Returns true when no batch is in flight.
	bool settle();

	/// Unloads every bank once, ignoring ref counts and without firing waiters. Callers must make
	/// settle() return true first: while a batch is in flight no SDK unload is issued.
	void unload_all();

	bool is_loaded(const std::string &file) const;
	/// True while any live bank is Queued or Pending.
	bool has_pending() const;

	/// The engine cannot tell whether the files of a sound are loaded, but one that has played is, until an unload.
	void note_played(Playable kind, uint64_t id);
	/// True while a bank is loading and the object may come from it. Use id 0 for one that the engine does not know yet.
	bool may_be_loading(Playable kind, uint64_t id) const;

	bool is_batch_in_flight() const;
	int ref_count(const std::string &file) const;

private:
	struct Entry {
		int refs = 0;
		uint64_t id = 0;
		BankState state = BankState::Queued;
		bool unload_deferred = false; // refs is 0; waits for the batch to finish
		std::vector<std::function<void(const std::string &)>> waiters;
	};

	void unload_now(uint64_t id);

	BankCallbacks m_cb;
	std::unordered_set<uint64_t> m_played_sounds;
	std::unordered_set<uint64_t> m_played_events;
	bool m_batch_in_flight = false;
	bool m_batching = false;
	int m_batch_loaded = 0;
	std::unordered_map<std::string, Entry> m_banks;
};

} // namespace amplitude_godot
