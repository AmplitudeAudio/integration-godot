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

#include "doctest.h"

#include "spatial/absorption.h"

#include <array>
#include <cmath>
#include <limits>
#include <vector>

using amplitude_godot::spatial::AbsorptionBands;
using amplitude_godot::spatial::sanitize_absorption;

TEST_CASE("absorption: nine values in range are kept") {
	const std::vector<float> values{ 0.0f, 0.1f, 0.2f, 0.3f, 0.4f, 0.5f, 0.6f, 0.8f, 1.0f };
	AbsorptionBands out{};
	REQUIRE(sanitize_absorption(values.data(), values.size(), out));
	for (size_t i = 0; i < out.size(); ++i) {
		CHECK(out[i] == values[i]);
	}
}

TEST_CASE("absorption: values outside 0..1 are clamped, so the SDK never takes the root of a negative") {
	const std::vector<float> values{ -0.5f, 1.5f, 1.0f, 1.0f, 2.0f, 2.0f, 2.0f, std::numeric_limits<float>::infinity(), -std::numeric_limits<float>::infinity() };
	AbsorptionBands out{};
	REQUIRE(sanitize_absorption(values.data(), values.size(), out));
	CHECK(out[0] == 0.0f);
	CHECK(out[1] == 1.0f);
	CHECK(out[7] == 1.0f);
	CHECK(out[8] == 0.0f);
	CHECK_FALSE(std::isnan(std::sqrt(1.0f - (out[4] + out[5] + out[6]) / 3.0f)));
}

TEST_CASE("absorption: a NaN value absorbs nothing") {
	std::vector<float> values(9, 0.5f);
	values[4] = std::numeric_limits<float>::quiet_NaN();
	AbsorptionBands out{};
	REQUIRE(sanitize_absorption(values.data(), values.size(), out));
	CHECK(out[4] == 0.0f);
	CHECK(out[3] == 0.5f);
}

TEST_CASE("absorption: any other number of values is refused and changes nothing") {
	const std::vector<float> values(10, 0.9f);
	for (const size_t count : { size_t(0), size_t(8), size_t(10) }) {
		AbsorptionBands out;
		out.fill(0.25f);
		CHECK_FALSE(sanitize_absorption(values.data(), count, out));
		for (const float band : out) {
			CHECK(band == 0.25f);
		}
	}
}
