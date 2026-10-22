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

#include "scene/amplitude_obstruction.h"

#include "spatial/obstruction_math.h"

#include <godot_cpp/core/class_db.hpp>

using namespace godot;

void AmplitudeObstruction::_bind_methods() {
	ClassDB::bind_method(D_METHOD("set_amount", "amount"), &AmplitudeObstruction::set_amount);
	ClassDB::bind_method(D_METHOD("get_amount"), &AmplitudeObstruction::get_amount);
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "amount", PROPERTY_HINT_RANGE, "0,1,0.01"), "set_amount", "get_amount");
}

void AmplitudeObstruction::set_amount(float amount) {
	_amount = amplitude_godot::spatial::saturate(amount);
}

float AmplitudeObstruction::get_amount() const {
	return _amount;
}
