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

namespace godot {

/// Child of a physics body: overrides the obstruction amount of that body (it wins over the physics material and
/// the groups). A plain node, read by the physics caster.
class AmplitudeObstruction : public Node {
	GDCLASS(AmplitudeObstruction, Node);

	float _amount = 1.0f;

protected:
	static void _bind_methods();

public:
	void set_amount(float amount);
	float get_amount() const;
};

} // namespace godot
