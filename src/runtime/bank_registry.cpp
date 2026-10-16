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

	if (!m_cb.load) {
		return false;
	}
	const std::optional<uint64_t> id = m_cb.load(file);
	if (!id) {
		return false;
	}

	Entry entry;
	entry.refs = 1;
	entry.id = *id;
	entry.state = BankState::Pending;
	if (on_loaded) {
		entry.waiters.push_back(std::move(on_loaded));
	}
	m_banks.emplace(file, std::move(entry));

	if (m_cb.start_load_sound_files) {
		m_cb.start_load_sound_files();
	}
	return true;
}

void BankRegistry::unload(const std::string &file) {
	auto it = m_banks.find(file);
	if (it == m_banks.end()) {
		return;
	}
	if (--it->second.refs > 0) {
		return;
	}
	const uint64_t id = it->second.id;
	m_banks.erase(it);
	if (m_cb.unload) {
		m_cb.unload(id);
	}
}

void BankRegistry::update() {
	if (!has_pending() || !m_cb.try_finalize_load_sound_files || !m_cb.try_finalize_load_sound_files()) {
		return;
	}

	// Collect first: waiters may call load()/unload() and mutate the map.
	std::vector<std::pair<std::string, std::vector<std::function<void(const std::string &)>>>> ready;
	for (auto &[file, entry] : m_banks) {
		if (entry.state == BankState::Pending) {
			entry.state = BankState::Loaded;
			ready.emplace_back(file, std::move(entry.waiters));
			entry.waiters.clear();
		}
	}
	for (auto &[file, waiters] : ready) {
		for (auto &waiter : waiters) {
			waiter(file);
		}
	}
}

void BankRegistry::unload_all() {
	std::unordered_map<std::string, Entry> banks;
	banks.swap(m_banks);
	if (!m_cb.unload) {
		return;
	}
	for (const auto &[file, entry] : banks) {
		m_cb.unload(entry.id);
	}
}

bool BankRegistry::is_loaded(const std::string &file) const {
	auto it = m_banks.find(file);
	return it != m_banks.end() && it->second.state == BankState::Loaded;
}

bool BankRegistry::has_pending() const {
	for (const auto &[file, entry] : m_banks) {
		if (entry.state == BankState::Pending) {
			return true;
		}
	}
	return false;
}

int BankRegistry::ref_count(const std::string &file) const {
	auto it = m_banks.find(file);
	return it == m_banks.end() ? 0 : it->second.refs;
}

} // namespace amplitude_godot
