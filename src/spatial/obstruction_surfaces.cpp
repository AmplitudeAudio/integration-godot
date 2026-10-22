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

#include "spatial/obstruction_surfaces.h"

#include "spatial/obstruction_math.h"

#include <algorithm>
#include <utility>

namespace amplitude_godot::spatial {

namespace {
// Returns the amount for the exact group name, or the nearest dotted parent that has one.
// Returns false when no name in the chain has an amount.
bool find_group_amount(const std::map<std::string, float> &p_groups, std::string p_name, float &r_amount) {
	while (!p_name.empty()) {
		const auto it = p_groups.find(p_name);
		if (it != p_groups.end()) {
			r_amount = it->second;
			return true;
		}
		const size_t dot = p_name.rfind('.');
		if (dot == std::string::npos) {
			break;
		}
		p_name.erase(dot);
	}
	return false;
}
} // namespace

void ObstructionSurfaces::build(float p_default_amount, std::map<std::string, float> p_material_amounts, std::map<std::string, float> p_group_amounts) {
	m_default = saturate(p_default_amount);
	m_materials.clear();
	for (const auto &[path, amount] : p_material_amounts) {
		m_materials[path] = saturate(amount);
	}
	m_groups.clear();
	for (const auto &[group, amount] : p_group_amounts) {
		m_groups[group] = saturate(amount);
	}
}

float ObstructionSurfaces::resolve(const SurfaceFacts &p_facts) const {
	if (p_facts.override_amount.has_value()) {
		return saturate(*p_facts.override_amount);
	}

	if (!p_facts.material_path.empty()) {
		const auto it = m_materials.find(p_facts.material_path);
		if (it != m_materials.end()) {
			return it->second;
		}
	}

	bool found = false;
	float best = 0.0f;
	for (const std::string &group : p_facts.groups) {
		float amount = 0.0f;
		if (find_group_amount(m_groups, group, amount)) {
			best = found ? std::max(best, amount) : amount;
			found = true;
		}
	}
	return found ? best : m_default;
}

} // namespace amplitude_godot::spatial
