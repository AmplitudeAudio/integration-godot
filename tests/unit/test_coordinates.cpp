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

#include "runtime/coordinates.h"

#include <SparkyStudios/Audio/Amplitude/Math/CartesianCoordinateSystem.h>

using namespace SparkyStudios::Audio::Amplitude;
using amplitude_godot::from_am_position;
using amplitude_godot::to_am_orientation;
using amplitude_godot::to_am_position;

namespace {
void check_vec(const AmVector3 &actual, const AmVector3 &expected) {
	for (int i = 0; i < 3; ++i) {
		CHECK(actual[i] == doctest::Approx(expected[i]).epsilon(1e-5));
	}
}
} // namespace

TEST_CASE("godot up maps to sdk up") {
	const CartesianCoordinateSystem sdk = CartesianCoordinateSystem::Default();
	check_vec(to_am_position(0, 1, 0, 1), sdk.GetUpVector());
}

TEST_CASE("godot forward (-Z) maps to sdk forward") {
	const CartesianCoordinateSystem sdk = CartesianCoordinateSystem::Default();
	check_vec(to_am_position(0, 0, -1, 1), sdk.GetForwardVector());
}

TEST_CASE("godot right (+X) maps to sdk right") {
	const CartesianCoordinateSystem sdk = CartesianCoordinateSystem::Default();
	check_vec(to_am_position(1, 0, 0, 1), sdk.GetRightVector());
}

TEST_CASE("units_per_meter scales positions") {
	check_vec(to_am_position(0, 2, 0, 2), to_am_position(0, 1, 0, 1));
}

TEST_CASE("orientation round-trips forward/up") {
	const float forward[3] = { 0.0f, 0.0f, -1.0f };
	const float up[3] = { 0.0f, 1.0f, 0.0f };
	const Orientation o = to_am_orientation(forward, up);
	const CartesianCoordinateSystem sdk = CartesianCoordinateSystem::Default();
	check_vec(o.GetForward(), sdk.GetForwardVector());
	check_vec(o.GetUp(), sdk.GetUpVector());
}

TEST_CASE("rotated orientation maps godot forward +X and up +Y to sdk forward +X and up +Z") {
	const float forward[3] = { 1.0f, 0.0f, 0.0f };
	const float up[3] = { 0.0f, 1.0f, 0.0f };
	const Orientation o = to_am_orientation(forward, up);
	check_vec(o.GetForward(), AmVector3{ 1.0f, 0.0f, 0.0f });
	check_vec(o.GetUp(), AmVector3{ 0.0f, 0.0f, 1.0f });
}

TEST_CASE("composite position: godot (1, 2, 3) maps to sdk (1, -3, 2)") {
	check_vec(to_am_position(1, 2, 3, 1), AmVector3{ 1.0f, -3.0f, 2.0f });
}

TEST_CASE("literal meters: godot (100, 0, 0) at 100 units per meter maps to sdk (1, 0, 0)") {
	check_vec(to_am_position(100, 0, 0, 100), AmVector3{ 1.0f, 0.0f, 0.0f });
}

TEST_CASE("non-positive units_per_meter falls back to 1 unit per meter") {
	check_vec(to_am_position(1, 2, 3, 0), to_am_position(1, 2, 3, 1));
	check_vec(to_am_position(1, 2, 3, -5), to_am_position(1, 2, 3, 1));
}

TEST_CASE("from_am_position inverts to_am_position") {
	check_vec(from_am_position(AmVector3{ 1.0f, -3.0f, 2.0f }, 1), AmVector3{ 1.0f, 2.0f, 3.0f });
	check_vec(from_am_position(to_am_position(4, -5, 6, 1), 1), AmVector3{ 4.0f, -5.0f, 6.0f });
	check_vec(from_am_position(to_am_position(100, 20, -30, 100), 100), AmVector3{ 100.0f, 20.0f, -30.0f });
	check_vec(from_am_position(AmVector3{ 1.0f, 0.0f, 0.0f }, 0), AmVector3{ 1.0f, 0.0f, 0.0f });
}
