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

namespace amplitude_godot::editor_model {

/// Coalesces bursts of events: each poke pushes the deadline to now + delay.
class Debouncer {
public:
	explicit Debouncer(double p_delay_s);

	void poke(double p_now_s);
	/// True once, when a poke is pending and its deadline has been reached.
	bool consume_if_due(double p_now_s);
	bool pending() const { return pending_; }

private:
	double delay_s_;
	double due_s_ = 0.0;
	bool pending_ = false;
};

} // namespace amplitude_godot::editor_model
