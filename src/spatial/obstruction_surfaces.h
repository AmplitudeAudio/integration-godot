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

#include "spatial/spatial_types.h"

#include <map>
#include <optional>
#include <string>
#include <vector>

namespace amplitude_godot::spatial {

// What is known about a surface hit: an optional script override, a material path and dotted group names.
struct SurfaceFacts {
	std::optional<float> override_amount;
	std::string material_path;
	std::vector<std::string> groups;
};

// Table resolving per-surface obstruction amounts from material paths and dotted group names.
class ObstructionSurfaces {
public:
	// Replaces the table. Every amount is clamped to [0, 1] when resolved.
	void build(float p_default_amount, std::map<std::string, float> p_material_amounts, std::map<std::string, float> p_group_amounts);

	// Resolves the amount in order: 1. override, 2. exact material path, 3. for each group the exact
	// name then each dotted parent, taking the highest match across groups, 4. default.
	float resolve(const SurfaceFacts &p_facts) const;

private:
	float m_default = 1.0f;
	std::map<std::string, float> m_materials;
	std::map<std::string, float> m_groups;
};

} // namespace amplitude_godot::spatial
