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

#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/core/class_db.hpp>

namespace godot {

/// Autoload node that starts the engine (when autostart is on), ticks it every frame, and
/// pauses/stops it on application events. `runtime.gd` simply extends it.
class AmplitudeRuntimeNode : public Node {
	GDCLASS(AmplitudeRuntimeNode, Node);

public:
	void _ready() override;
	void _process(double p_delta) override;
	void _exit_tree() override;
	void _notification(int p_what);

	/// True while at least one runtime node is in the SceneTree (something ticks the engine).
	static bool is_active();

protected:
	static void _bind_methods();

private:
	void suspend();
	void resume();

	uint64_t _last_ticks_usec = 0;
	bool _suspended_by_runtime = false;
	bool _counted = false;
};

} // namespace godot
