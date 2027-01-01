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

#include "runtime/bank_registry.h"

#include <utility>

namespace amplitude_godot {

BankRegistry::BankRegistry(BankCallbacks cb) :
		m_cb(std::move(cb)) {}

bool BankRegistry::load(const std::string &file, std::function<void(const std::string &)> on_loaded) {
	auto it = m_banks.find(file);
	if (it != m_banks.end()) {
		Entry &entry = it->second;
		if (entry.unload_deferred) {
			// Revive a bank whose SDK unload has not run yet; it keeps its state.
			entry.unload_deferred = false;
			entry.refs = 0;
		}
		++entry.refs;
		if (entry.state == BankState::Loaded) {
			if (on_loaded) {
				on_loaded(file);
			}
		} else if (on_loaded) {
			entry.waiters.push_back(std::move(on_loaded));
		}
		return true;
	}

	Entry entry;
	entry.refs = 1;
	if (on_loaded) {
		entry.waiters.push_back(std::move(on_loaded));
	}

	if (m_batch_in_flight) {
		// Never touch the SDK's bank map while its worker pool may be reading it.
		entry.state = BankState::Queued;
		m_banks.emplace(file, std::move(entry));
		return true;
	}

	if (!m_cb.load) {
		return false;
	}
	const std::optional<uint64_t> id = m_cb.load(file);
	if (!id) {
		return false;
	}
	entry.id = *id;
	entry.state = BankState::Pending;
	m_banks.emplace(file, std::move(entry));

	if (m_batching) {
		++m_batch_loaded;
	} else {
		m_batch_in_flight = true;
		if (m_cb.start_load_sound_files) {
			m_cb.start_load_sound_files();
		}
	}
	return true;
}

void BankRegistry::begin_batch() {
	m_batching = true;
	m_batch_loaded = 0;
}

void BankRegistry::end_batch() {
	const bool any = m_batch_loaded > 0;
	m_batching = false;
	m_batch_loaded = 0;
	if (any && !m_batch_in_flight) {
		m_batch_in_flight = true;
		if (m_cb.start_load_sound_files) {
			m_cb.start_load_sound_files();
		}
	}
}

void BankRegistry::unload(const std::string &file) {
	auto it = m_banks.find(file);
	if (it == m_banks.end() || it->second.unload_deferred) {
		return;
	}
	Entry &entry = it->second;
	if (--entry.refs > 0) {
		return;
	}
	entry.waiters.clear();
	if (entry.state == BankState::Queued) {
		m_banks.erase(it);
	} else if (m_batch_in_flight) {
		entry.unload_deferred = true;
	} else {
		const uint64_t id = entry.id;
		m_banks.erase(it);
		unload_now(id);
	}
}

void BankRegistry::unload_now(uint64_t id) {
	// The bank may have held any of them.
	m_played_sounds.clear();
	m_played_events.clear();
	if (m_cb.unload) {
		m_cb.unload(id);
	}
}

void BankRegistry::update() {
	if (!m_batch_in_flight || !m_cb.try_finalize_load_sound_files || !m_cb.try_finalize_load_sound_files()) {
		return;
	}
	m_batch_in_flight = false;

	// The pool is idle now. Run deferred unloads first, then send the queued banks as one batch.
	std::vector<std::string> queued;
	std::vector<std::pair<std::string, std::vector<std::function<void(const std::string &)>>>> ready;
	for (auto it = m_banks.begin(); it != m_banks.end();) {
		Entry &entry = it->second;
		if (entry.unload_deferred) {
			const uint64_t id = entry.id;
			it = m_banks.erase(it);
			unload_now(id);
			continue;
		}
		if (entry.state == BankState::Pending) {
			entry.state = BankState::Loaded;
			ready.emplace_back(it->first, std::move(entry.waiters));
			entry.waiters.clear();
		} else if (entry.state == BankState::Queued) {
			queued.push_back(it->first);
		}
		++it;
	}

	int sent = 0;
	for (const std::string &file : queued) {
		Entry &entry = m_banks.at(file);
		const std::optional<uint64_t> id = m_cb.load ? m_cb.load(file) : std::nullopt;
		if (!id) {
			m_banks.erase(file); // waiters are dropped, like a failed direct load
			continue;
		}
		entry.id = *id;
		entry.state = BankState::Pending;
		++sent;
	}
	if (sent > 0) {
		m_batch_in_flight = true;
		if (m_cb.start_load_sound_files) {
			m_cb.start_load_sound_files();
		}
	}

	// Waiters last: they may call load()/unload() and mutate the map.
	for (auto &[file, waiters] : ready) {
		for (auto &waiter : waiters) {
			waiter(file);
		}
	}
}

bool BankRegistry::settle() {
	if (m_batch_in_flight && m_cb.try_finalize_load_sound_files && m_cb.try_finalize_load_sound_files()) {
		m_batch_in_flight = false;
	}
	return !m_batch_in_flight;
}

void BankRegistry::unload_all() {
	std::unordered_map<std::string, Entry> banks;
	banks.swap(m_banks);
	m_played_sounds.clear();
	m_played_events.clear();
	const bool skip_sdk = m_batch_in_flight;
	m_batch_in_flight = false;
	m_batching = false;
	m_batch_loaded = 0;
	if (!m_cb.unload || skip_sdk) {
		return;
	}
	for (const auto &[file, entry] : banks) {
		if (entry.state != BankState::Queued) { // Queued banks were never sent to the SDK
			m_cb.unload(entry.id);
		}
	}
}

bool BankRegistry::is_loaded(const std::string &file) const {
	auto it = m_banks.find(file);
	return it != m_banks.end() && !it->second.unload_deferred && it->second.state == BankState::Loaded;
}

bool BankRegistry::has_pending() const {
	for (const auto &[file, entry] : m_banks) {
		if (!entry.unload_deferred && entry.state != BankState::Loaded) {
			return true;
		}
	}
	return false;
}

void BankRegistry::note_played(Playable kind, uint64_t id) {
	(kind == Playable::Sound ? m_played_sounds : m_played_events).insert(id);
}

bool BankRegistry::may_be_loading(Playable kind, uint64_t id) const {
	const auto &played = kind == Playable::Sound ? m_played_sounds : m_played_events;
	return has_pending() && (id == 0 || played.count(id) == 0);
}

bool BankRegistry::is_batch_in_flight() const {
	return m_batch_in_flight;
}

int BankRegistry::ref_count(const std::string &file) const {
	auto it = m_banks.find(file);
	return it == m_banks.end() ? 0 : it->second.refs;
}

} // namespace amplitude_godot
