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

#include "spatial/obstruction_math.h"

#include <cmath>
#include <vector>

using namespace amplitude_godot::spatial;
using doctest::Approx;

TEST_CASE("transmission only ever increases with more surfaces") {
	const std::vector<float> strong = { 0.9f };
	const std::vector<float> strong_then_weak = { 0.9f, 0.1f };
	CHECK(combine_transmission({}) == Approx(0.0f));
	CHECK(combine_transmission(strong) == Approx(0.9f));
	CHECK(combine_transmission(strong_then_weak) == Approx(0.91f));
	CHECK(combine_transmission(strong_then_weak) > combine_transmission(strong));
}

TEST_CASE("full surfaces saturate at one") {
	const std::vector<float> walls = { 1.0f, 1.0f, 0.5f };
	CHECK(combine_transmission(walls) == Approx(1.0f));
}

TEST_CASE("transmission clamps each amount to the unit range") {
	CHECK(combine_transmission({ 2.0f }) == Approx(1.0f));
	CHECK(combine_transmission({ -0.5f }) == Approx(0.0f));
}

TEST_CASE("distance scale is flat then linear") {
	CHECK(distance_scale(0.0f, 1000.0f, 5000.0f) == Approx(1.0f));
	CHECK(distance_scale(1000.0f, 1000.0f, 5000.0f) == Approx(1.0f));
	CHECK(distance_scale(3000.0f, 1000.0f, 5000.0f) == Approx(0.5f));
	CHECK(distance_scale(5000.0f, 1000.0f, 5000.0f) == Approx(0.0f));
	CHECK(distance_scale(9000.0f, 1000.0f, 5000.0f) == Approx(0.0f));
}

TEST_CASE("distance scale tolerates a degenerate range") {
	CHECK(distance_scale(10.0f, 1000.0f, 1000.0f) == Approx(1.0f));
	CHECK(distance_scale(2000.0f, 1000.0f, 1000.0f) == Approx(0.0f));
}

TEST_CASE("smoothing uses attack when rising and release when falling") {
	// One time constant covers ~63% of the gap.
	CHECK(smooth_to(0.0f, 1.0f, 0.1f, 0.1f, 1.0f) == Approx(0.632f).epsilon(0.01));
	CHECK(smooth_to(1.0f, 0.0f, 0.1f, 1.0f, 0.1f) == Approx(0.368f).epsilon(0.01));
	CHECK(smooth_to(0.0f, 1.0f, 0.1f, 1.0f, 0.01f) < 0.2f);
}

TEST_CASE("zero time constants snap") {
	CHECK(smooth_to(0.0f, 1.0f, 0.016f, 0.0f, 0.5f) == Approx(1.0f));
	CHECK(smooth_to(1.0f, 0.25f, 0.016f, 0.5f, 0.0f) == Approx(0.25f));
}

TEST_CASE("smoothing is frame rate independent") {
	float a = 0.0f;
	for (int i = 0; i < 10; i++) {
		a = smooth_to(a, 1.0f, 0.01f, 0.2f, 0.2f);
	}
	const float b = smooth_to(0.0f, 1.0f, 0.1f, 0.2f, 0.2f);
	CHECK(a == Approx(b).epsilon(0.001));
}

TEST_CASE("open direct path gives neither obstruction nor occlusion") {
	const Classification c = classify(0.0f, false, true);
	CHECK(c.obstruction == Approx(0.0f));
	CHECK(c.occlusion == Approx(0.0f));
}

TEST_CASE("blocked direct with an open indirect path is obstruction") {
	const Classification c = classify(0.8f, true, true);
	CHECK(c.obstruction == Approx(0.8f));
	CHECK(c.occlusion == Approx(0.0f));
}

TEST_CASE("everything blocked is occlusion and resets obstruction") {
	const Classification c = classify(0.8f, false, true);
	CHECK(c.obstruction == Approx(0.0f));
	CHECK(c.occlusion == Approx(0.8f));
}

TEST_CASE("single ray mode never occludes") {
	const Classification c = classify(0.8f, false, false);
	CHECK(c.obstruction == Approx(0.8f));
	CHECK(c.occlusion == Approx(0.0f));
}

TEST_CASE("direct amounts at the blocked epsilon count as open") {
	const Classification c = classify(kBlockedEpsilon, false, true);
	CHECK(c.obstruction == Approx(0.0f));
	CHECK(c.occlusion == Approx(0.0f));
}

TEST_CASE("disk offsets are deterministic and inside the unit disk") {
	const std::vector<Vec2> a = make_disk_offsets(16, 1337);
	const std::vector<Vec2> b = make_disk_offsets(16, 1337);
	const std::vector<Vec2> c = make_disk_offsets(16, 7);

	REQUIRE(a.size() == 16);
	bool differs = false;
	for (size_t i = 0; i < 16; i++) {
		CHECK(a[i].x == b[i].x);
		CHECK(a[i].y == b[i].y);
		CHECK(std::sqrt(a[i].x * a[i].x + a[i].y * a[i].y) <= 1.0001f);
		differs = differs || a[i].x != c[i].x || a[i].y != c[i].y;
	}
	CHECK(differs);
	CHECK(make_disk_offsets(0, 1).size() == 1);
}

TEST_CASE("disk offsets with seed zero use the default seed") {
	const std::vector<Vec2> zero = make_disk_offsets(8, 0);
	const std::vector<Vec2> fallback = make_disk_offsets(8, 0x9E3779B9u);
	REQUIRE(zero.size() == fallback.size());
	for (size_t i = 0; i < zero.size(); i++) {
		CHECK(zero[i].x == fallback[i].x);
		CHECK(zero[i].y == fallback[i].y);
	}
}
