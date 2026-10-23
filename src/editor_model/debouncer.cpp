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

#include "editor_model/debouncer.h"

namespace amplitude_godot::editor_model {

Debouncer::Debouncer(double p_delay_s) :
		delay_s_(p_delay_s) {}

void Debouncer::poke(double p_now_s) {
	due_s_ = p_now_s + delay_s_;
	pending_ = true;
}

bool Debouncer::consume_if_due(double p_now_s) {
	if (!pending_ || p_now_s < due_s_) {
		return false;
	}
	pending_ = false;
	return true;
}

} // namespace amplitude_godot::editor_model
