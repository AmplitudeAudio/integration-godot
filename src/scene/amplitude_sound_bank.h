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
#include "types/amplitude_refs.h"

#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/string.hpp>

#include <cstdint>

namespace godot {

/// Loads a sound bank into the engine while in the scene tree, and releases it on exit or engine stop.
/// Each node holds at most one reference on its bank. The engine drops every reference when it stops,
/// so the node only trusts its reference while the engine session that granted it is still running.
class AmplitudeSoundBank : public Node, public amplitude_godot::AmplitudeService::Client {
	GDCLASS(AmplitudeSoundBank, Node);

public:
	enum LoadOn {
		LOAD_ON_NONE,
		LOAD_ON_ENTER_TREE,
		LOAD_ON_READY,
	};

	enum UnloadOn {
		UNLOAD_ON_NONE,
		UNLOAD_ON_EXIT_TREE,
	};

private:
	Ref<AmplitudeSoundBankRef> _bank;
	LoadOn _load_on = LOAD_ON_ENTER_TREE;
	UnloadOn _unload_on = UNLOAD_ON_EXIT_TREE;
	bool _registered = false;
	/// The node wants its bank: set by load() and by the load_on point, cleared by unload() and the
	/// unload_on point. A wanted bank is loaded at every engine start.
	bool _wanted = false;
	/// The node holds one reference on _loaded_file, granted in engine session _session.
	bool _bank_loaded = false;
	uint64_t _session = 0;
	String _loaded_file;
	/// "loaded" was emitted for the current reference. "unloaded" pairs with it.
	bool _loaded_announced = false;

	/// True when this node holds a reference that the running engine still backs.
	bool holds_reference() const;
	/// Forgets a reference the engine no longer backs (the engine dropped it on stop).
	void forget_stale_reference();
	void load_internal(bool p_explicit);
	/// Drops this node's reference, if it holds one, and emits "unloaded" when it had announced "loaded".
	void release();
	void announce_loaded();
	void disconnect_bank_loaded();

protected:
	static void _bind_methods();

public:
	void _enter_tree() override;
	void _ready() override;
	void _exit_tree() override;

	void on_engine_started() override;
	void on_engine_stopping() override;
	PackedStringArray _get_configuration_warnings() const override;

	/// Receives Amplitude.bank_loaded while this node waits for its bank.
	void _on_bank_loaded(const String &p_file);

	void load();
	void unload();
	bool is_loaded() const;

	void set_bank(const Ref<AmplitudeSoundBankRef> &p_bank);
	Ref<AmplitudeSoundBankRef> get_bank() const;
	void set_load_on(LoadOn p_load_on);
	LoadOn get_load_on() const;
	void set_unload_on(UnloadOn p_unload_on);
	UnloadOn get_unload_on() const;
};

} // namespace godot

VARIANT_ENUM_CAST(godot::AmplitudeSoundBank::LoadOn);
VARIANT_ENUM_CAST(godot::AmplitudeSoundBank::UnloadOn);
