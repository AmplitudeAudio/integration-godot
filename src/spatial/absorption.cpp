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

#include "spatial/absorption.h"

#include <algorithm>
#include <cmath>

namespace amplitude_godot::spatial {

bool sanitize_absorption(const float *values, std::size_t count, AbsorptionBands &out) {
	if (count != out.size()) {
		return false;
	}
	std::transform(values, values + count, out.begin(), [](float value) {
		return std::isnan(value) ? 0.0f : std::clamp(value, 0.0f, 1.0f);
	});
	return true;
}

} // namespace amplitude_godot::spatial
