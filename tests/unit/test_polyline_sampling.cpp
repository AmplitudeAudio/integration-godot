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

#include "spatial/polyline_sampling.h"

using namespace amplitude_godot::spatial;
using doctest::Approx;

TEST_CASE("resampling places points at equal distances") {
	const std::vector<Vec3> line = { Vec3(0, 0, 0), Vec3(10, 0, 0) };

	const std::vector<Vec3> points = resample_by_arc_length(line, 2.5f, false);
	REQUIRE(points.size() == 5);
	for (int i = 0; i < 5; ++i) {
		CHECK(points[i].x == Approx(i * 2.5f));
	}
}

TEST_CASE("resampling follows corners by arc length") {
	const std::vector<Vec3> line = { Vec3(0, 0, 0), Vec3(1, 0, 0), Vec3(1, 0, 1) };

	const std::vector<Vec3> points = resample_by_arc_length(line, 1.0f, false);
	REQUIRE(points.size() == 3);
	CHECK(points[1].x == Approx(1.0f));
	CHECK(points[1].z == Approx(0.0f));
	CHECK(points[2].z == Approx(1.0f));
}

TEST_CASE("a closed polyline wraps without duplicating the start") {
	const std::vector<Vec3> square = { Vec3(0, 0, 0), Vec3(1, 0, 0), Vec3(1, 0, 1), Vec3(0, 0, 1) };

	const std::vector<Vec3> points = resample_by_arc_length(square, 1.0f, true);
	CHECK(points.size() == 4);
}

TEST_CASE("degenerate input is handled") {
	const std::vector<Vec3> one = { Vec3(5, 5, 5) };
	CHECK(resample_by_arc_length(one, 1.0f, false).size() == 1);
	CHECK(resample_by_arc_length({}, 1.0f, false).empty());
	CHECK(resample_by_arc_length(one, 0.0f, false).size() == 1);

	const std::vector<Vec3> two = { Vec3(0, 0, 0), Vec3(1, 0, 0) };
	CHECK(resample_by_arc_length(two, 0.0f, false) == two);
	CHECK(resample_by_arc_length(two, -1.0f, false) == two);
}

TEST_CASE("coincident points do not divide by zero") {
	const std::vector<Vec3> line = { Vec3(0, 0, 0), Vec3(0, 0, 0), Vec3(1, 0, 0) };
	const std::vector<Vec3> points = resample_by_arc_length(line, 0.5f, false);
	REQUIRE(points.size() == 3);
	CHECK(points[2].x == Approx(1.0f));
}
