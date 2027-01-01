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

#include "types/amplitude_wall_material.h"

#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

#include <SparkyStudios/Audio/Amplitude/Amplitude.h>

#include <algorithm>
#include <iterator>

namespace godot {

AmplitudeWallMaterial::AmplitudeWallMaterial() {
	const SparkyStudios::Audio::Amplitude::RoomWallMaterial gypsum(SparkyStudios::Audio::Amplitude::eRoomWallMaterialType_GypsumBoard);
	static_assert(std::size(gypsum.m_absorptionCoefficients) == std::tuple_size_v<amplitude_godot::spatial::AbsorptionBands>);
	std::copy(std::begin(gypsum.m_absorptionCoefficients), std::end(gypsum.m_absorptionCoefficients), _absorption.begin());
}

void AmplitudeWallMaterial::_bind_methods() {
	ClassDB::bind_method(D_METHOD("set_absorption", "absorption"), &AmplitudeWallMaterial::set_absorption);
	ClassDB::bind_method(D_METHOD("get_absorption"), &AmplitudeWallMaterial::get_absorption);
	ADD_PROPERTY(PropertyInfo(Variant::PACKED_FLOAT32_ARRAY, "absorption"), "set_absorption", "get_absorption");
}

void AmplitudeWallMaterial::set_absorption(const PackedFloat32Array &p_absorption) {
	if (!amplitude_godot::spatial::sanitize_absorption(p_absorption.ptr(), static_cast<size_t>(p_absorption.size()), _absorption)) {
		UtilityFunctions::push_error(String("[Amplitude] AmplitudeWallMaterial.absorption needs 9 values, one per octave band, got ") + String::num_int64(p_absorption.size()));
		return;
	}
	emit_changed();
}

PackedFloat32Array AmplitudeWallMaterial::get_absorption() const {
	PackedFloat32Array values;
	values.resize(static_cast<int64_t>(_absorption.size()));
	std::copy(_absorption.begin(), _absorption.end(), values.ptrw());
	return values;
}

} // namespace godot
