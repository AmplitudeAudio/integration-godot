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

#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/variant/string.hpp>

namespace godot {
class AmplitudeBank : public Node, public amplitude_godot::AmplitudeService::Client {
	GDCLASS(AmplitudeBank, Node);

public:
	void _enter_tree() override;
	void _ready() override;
	void _exit_tree() override;

	void on_engine_started() override;
	void on_engine_stopping() override;

	void load_bank();
	void unload_bank();

	void set_bank_path(const String &path);
	String get_bank_path() const;

	void set_load_on_ready(bool load_on_ready);
	bool is_load_on_ready() const;

protected:
	static void _bind_methods();

private:
	String _bank_path;
	bool _load_on_ready = false;
	/// This node holds one reference on _loaded_path in the service's bank registry.
	bool _bank_loaded = false;
	String _loaded_path;
	bool _registered = false;
};
} // namespace godot
