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

#include "spatial/spatial_math.h"

#include <cmath>

using namespace amplitude_godot::spatial;
using doctest::Approx;

namespace {
OrientedBox make_box(Vec3 p_center, Vec3 p_half, Mat3 p_basis = Mat3()) {
	OrientedBox box;
	box.center = p_center;
	box.half_extents = p_half;
	box.basis = p_basis;
	return box;
}

Vec3 operator*(const Mat3 &p_m, const Vec3 &p_v) {
	return p_m.to_world(p_v);
}

// Rotation by p_deg around the Y axis (right-handed).
Mat3 rot_y(float p_deg) {
	const float r = p_deg * 3.14159265358979f / 180.0f;
	const float c = std::cos(r), s = std::sin(r);
	Mat3 m;
	m.x_axis = Vec3(c, 0, -s);
	m.y_axis = Vec3(0, 1, 0);
	m.z_axis = Vec3(s, 0, c);
	return m;
}

// Rotation by p_deg around the Z axis (right-handed).
Mat3 rot_z(float p_deg) {
	const float r = p_deg * 3.14159265358979f / 180.0f;
	const float c = std::cos(r), s = std::sin(r);
	Mat3 m;
	m.x_axis = Vec3(c, s, 0);
	m.y_axis = Vec3(-s, c, 0);
	m.z_axis = Vec3(0, 0, 1);
	return m;
}

Mat3 rot_x(float p_deg) {
	const float r = p_deg * 3.14159265358979f / 180.0f;
	const float c = std::cos(r), s = std::sin(r);
	Mat3 m;
	m.x_axis = Vec3(1, 0, 0);
	m.y_axis = Vec3(0, c, s);
	m.z_axis = Vec3(0, -s, c);
	return m;
}

Mat3 compose(const Mat3 &p_a, const Mat3 &p_b) {
	Mat3 m;
	m.x_axis = p_a.to_world(p_b.x_axis);
	m.y_axis = p_a.to_world(p_b.y_axis);
	m.z_axis = p_a.to_world(p_b.z_axis);
	return m;
}

float dist(const Vec3 &p_a, const Vec3 &p_b) {
	return (p_a - p_b).length();
}
} // namespace

TEST_CASE("an axis aligned box contains its interior and surface") {
	const OrientedBox box = make_box(Vec3(1, 0, 0), Vec3(0.5f, 0.5f, 0.5f));
	CHECK(contains(box, Vec3(1, 0, 0)));
	CHECK(contains(box, Vec3(1.49f, 0.49f, -0.49f)));
	CHECK(contains(box, Vec3(1.5f, 0, 0)));
	CHECK_FALSE(contains(box, Vec3(1.51f, 0, 0)));
	CHECK_FALSE(contains(box, Vec3(1, 0, 0.6f)));
}

TEST_CASE("a rotated box is tested in its own frame") {
	// 90 degrees around Y turns the long X axis into Z.
	const OrientedBox box = make_box(Vec3(), Vec3(1.0f, 0.1f, 0.1f), rot_y(90));
	CHECK(contains(box, Vec3(0, 0, 0.9f)));
	CHECK(contains(box, Vec3(0, 0, -0.9f)));
	CHECK_FALSE(contains(box, Vec3(0.9f, 0, 0)));
}

TEST_CASE("distance is zero inside and euclidean outside") {
	const OrientedBox box = make_box(Vec3(), Vec3(0.5f, 0.5f, 0.5f));
	CHECK(distance_to(box, Vec3(0.1f, 0.1f, 0.1f)) == Approx(0.0f));
	CHECK(distance_to(box, Vec3(0.8f, 0, 0)) == Approx(0.3f));
	CHECK(distance_to(box, Vec3(0.8f, 0.9f, 0)) == Approx(Vec3(0.3f, 0.4f, 0).length()));
}

TEST_CASE("environment factor blends linearly outside the box") {
	const OrientedBox box = make_box(Vec3(), Vec3(0.5f, 0.5f, 0.5f));
	CHECK(environment_factor(box, 1.0f, Vec3(0, 0, 0)) == Approx(1.0f));
	CHECK(environment_factor(box, 1.0f, Vec3(1, 0, 0)) == Approx(0.5f));
	CHECK(environment_factor(box, 1.0f, Vec3(1.5f, 0, 0)) == Approx(0.0f));
	CHECK(environment_factor(box, 1.0f, Vec3(4, 0, 0)) == Approx(0.0f));
}

TEST_CASE("a zero blend distance is a hard edge") {
	const OrientedBox box = make_box(Vec3(), Vec3(0.5f, 0.5f, 0.5f));
	CHECK(environment_factor(box, 0.0f, Vec3(0.5f, 0, 0)) == Approx(1.0f));
	CHECK(environment_factor(box, 0.0f, Vec3(0.51f, 0, 0)) == Approx(0.0f));
}

TEST_CASE("the smallest containing room wins") {
	const std::vector<RoomCandidate> rooms = {
		{ 1, make_box(Vec3(), Vec3(5, 5, 5)) },
		{ 2, make_box(Vec3(), Vec3(1, 1, 1)) },
		{ 3, make_box(Vec3(20, 0, 0), Vec3(1, 1, 1)) },
	};
	CHECK(pick_room(rooms, Vec3(0, 0, 0)) == 2);
	CHECK(pick_room(rooms, Vec3(3, 0, 0)) == 1);
	CHECK(pick_room(rooms, Vec3(20, 0, 0)) == 3);
	CHECK(pick_room(rooms, Vec3(90, 0, 0)) == 0);
}

TEST_CASE("equal volumes keep the earlier room") {
	const std::vector<RoomCandidate> rooms = {
		{ 7, make_box(Vec3(), Vec3(1, 1, 1)) },
		{ 8, make_box(Vec3(), Vec3(1, 1, 1)) },
	};
	CHECK(pick_room(rooms, Vec3()) == 7);
	CHECK(pick_room({}, Vec3()) == 0);
}

TEST_CASE("a box zone matches the oriented box math") {
	const OrientedBox box = make_box(Vec3(1, 0, 0), Vec3(0.5f, 0.5f, 0.5f));
	const ZoneShape zone = ZoneShape::box(box.center, box.basis, box.half_extents);

	for (const Vec3 &p : { Vec3(1, 0, 0), Vec3(1.8f, 0, 0), Vec3(1, 0.9f, 0), Vec3(4, 0, 0) }) {
		CHECK(distance_to(zone, p) == Approx(distance_to(box, p)));
		CHECK(environment_factor(zone, 1.0f, p) == Approx(environment_factor(box, 1.0f, p)));
	}
}

TEST_CASE("the zone kind decides which extents matter") {
	const ZoneShape box = ZoneShape::box(Vec3(), Mat3(), Vec3(0.1f, 0.2f, 0.3f));
	CHECK(box.kind == ZoneKind::Box);
	CHECK(box.extents == Vec3(0.1f, 0.2f, 0.3f));
}

TEST_CASE("the zone factories clamp negative sizes to zero") {
	CHECK(ZoneShape::box(Vec3(), Mat3(), Vec3(-1, 2, -3)).extents == Vec3(0, 2, 0));
	CHECK(ZoneShape::sphere(Vec3(), -1).extents.x == 0.0f);
	CHECK(ZoneShape::capsule(Vec3(), Mat3(), -1, -2).extents == Vec3(0, 0, 0));
	CHECK(ZoneShape::cone(Vec3(), Mat3(), -1, -2).extents == Vec3(0, 0, 0));
}

TEST_CASE("a sphere zone is distance to the surface") {
	const ZoneShape zone = ZoneShape::sphere(Vec3(1, 0, 0), 0.5f);
	CHECK(zone.kind == ZoneKind::Sphere);

	CHECK(distance_to(zone, Vec3(1, 0, 0)) == Approx(0.0f));
	CHECK(distance_to(zone, Vec3(1.5f, 0, 0)) == Approx(0.0f)); // on the surface
	CHECK(distance_to(zone, Vec3(2, 0, 0)) == Approx(0.5f));
	CHECK(distance_to(zone, Vec3(1, 0, 0.9f)) == Approx(0.4f));
}

TEST_CASE("a sphere zone blends linearly outside") {
	const ZoneShape zone = ZoneShape::sphere(Vec3(), 0.5f);
	CHECK(environment_factor(zone, 1.0f, Vec3(0, 0.2f, 0)) == Approx(1.0f));
	CHECK(environment_factor(zone, 1.0f, Vec3(1, 0, 0)) == Approx(0.5f));
	CHECK(environment_factor(zone, 1.0f, Vec3(1.5f, 0, 0)) == Approx(0.0f));
	CHECK(environment_factor(zone, 0.0f, Vec3(0.51f, 0, 0)) == Approx(0.0f));
	// Radius 1, blend 1: 0.5 at 1.5 m.
	CHECK(environment_factor(ZoneShape::sphere(Vec3(), 1.0f), 1.0f, Vec3(1.5f, 0, 0)) == Approx(0.5f));
}

TEST_CASE("a sphere zone ignores rotation") {
	ZoneShape zone = ZoneShape::sphere(Vec3(), 0.5f);
	const float before = distance_to(zone, Vec3(1.2f, 0.3f, -0.4f));
	zone.basis = compose(rot_y(77), compose(rot_x(33), rot_z(12)));
	CHECK(distance_to(zone, Vec3(1.2f, 0.3f, -0.4f)) == Approx(before));
}

TEST_CASE("a zero radius sphere is a point") {
	const ZoneShape zone = ZoneShape::sphere(Vec3(), 0.0f);
	CHECK(distance_to(zone, Vec3()) == Approx(0.0f));
	CHECK(distance_to(zone, Vec3(0.1f, 0, 0)) == Approx(0.1f));
}

TEST_CASE("an upright capsule measures to its axis segment") {
	// radius 0.5, half height 1.5 -> the segment runs from y = -1 to y = +1.
	const ZoneShape zone = ZoneShape::capsule(Vec3(), Mat3(), 0.5f, 1.5f);
	CHECK(zone.kind == ZoneKind::Capsule);

	CHECK(distance_to(zone, Vec3(0, 0, 0)) == Approx(0.0f));
	CHECK(distance_to(zone, Vec3(0.4f, 0.6f, 0)) == Approx(0.0f)); // inside the cylinder
	CHECK(distance_to(zone, Vec3(0, 1.5f, 0)) == Approx(0.0f)); // tip of the cap
	CHECK(distance_to(zone, Vec3(0, 2, 0)) == Approx(0.5f)); // above the cap
	CHECK(distance_to(zone, Vec3(0.8f, 0, 0)) == Approx(0.3f)); // beside the cylinder
	CHECK(distance_to(zone, Vec3(0, -2.5f, 0)) == Approx(1.0f)); // below the other cap
}

TEST_CASE("a capsule corner is measured to the cap, not the box") {
	const ZoneShape zone = ZoneShape::capsule(Vec3(), Mat3(), 0.5f, 1.5f);
	// Cap centre at (0,1,0): the point (0.3,1.4,0) is 0.5 away from it, so on the surface.
	CHECK(distance_to(zone, Vec3(0.3f, 1.4f, 0)) == Approx(0.0f).epsilon(0.001f));
	CHECK(distance_to(zone, Vec3(0.6f, 1.6f, 0)) == Approx(Vec3(0.6f, 0.6f, 0).length() - 0.5f));
}

TEST_CASE("a capsule follows the node's local Y axis") {
	const Mat3 basis = rot_z(90); // local Y -> world -X
	const ZoneShape zone = ZoneShape::capsule(Vec3(), basis, 0.5f, 1.5f);
	const Vec3 axis = basis.up();

	CHECK(distance_to(zone, axis * 2.0f) == Approx(0.5f));
	CHECK(distance_to(zone, Vec3(0, 1, 0) * 2.0f) == Approx(1.5f));
}

TEST_CASE("a capsule shorter than its radius is a sphere") {
	const ZoneShape zone = ZoneShape::capsule(Vec3(), Mat3(), 0.5f, 0.1f);
	CHECK(distance_to(zone, Vec3(0, 0.8f, 0)) == Approx(0.3f));
	CHECK(distance_to(zone, Vec3(0.8f, 0, 0)) == Approx(0.3f));
}

TEST_CASE("a capsule zone blends linearly outside") {
	const ZoneShape zone = ZoneShape::capsule(Vec3(), Mat3(), 0.5f, 1.5f);
	CHECK(environment_factor(zone, 1.0f, Vec3(0, 0, 0)) == Approx(1.0f));
	CHECK(environment_factor(zone, 1.0f, Vec3(1, 0, 0)) == Approx(0.5f));
	CHECK(environment_factor(zone, 1.0f, Vec3(0, 3, 0)) == Approx(0.0f));
}

// Cones open along forward() = -Z in this space, so Flax's +Z test points are mirrored along Z.
TEST_CASE("a cone contains the points between the apex and the base") {
	const ZoneShape zone = ZoneShape::cone(Vec3(), Mat3(), 1.0f, 2.0f);
	CHECK(zone.kind == ZoneKind::Cone);

	CHECK(distance_to(zone, Vec3(0, 0, 0)) == Approx(0.0f)); // the apex
	CHECK(distance_to(zone, Vec3(0, 0, -1)) == Approx(0.0f)); // on the axis
	CHECK(distance_to(zone, Vec3(0.4f, 0, -1)) == Approx(0.0f)); // radius at t=1 is 0.5
	CHECK(distance_to(zone, Vec3(0.9f, 0, -2)) == Approx(0.0f)); // on the base disc
}

TEST_CASE("a cone is narrow near the apex") {
	const ZoneShape zone = ZoneShape::cone(Vec3(), Mat3(), 1.0f, 2.0f);
	CHECK(distance_to(zone, Vec3(0.4f, 0, -0.2f)) > 0.0f); // radius at t=0.2 is only 0.1
}

TEST_CASE("distance behind the apex, past the base and to the slanted side") {
	const ZoneShape zone = ZoneShape::cone(Vec3(), Mat3(), 1.0f, 2.0f);

	CHECK(distance_to(zone, Vec3(0, 0, 0.3f)) == Approx(0.3f));
	CHECK(distance_to(zone, Vec3(0, 0, -2.5f)) == Approx(0.5f));
	// (t=1, rho=1) to the slanted edge (0,0)-(2,1): |1*0.4472 - 1*0.8944| = 0.4472
	CHECK(distance_to(zone, Vec3(1, 0, -1)) == Approx(0.4472f).epsilon(0.001f));
	// Beyond the rim: nearest point is the rim (t=2, rho=1); the offset is (1, 0.5)
	CHECK(distance_to(zone, Vec3(1.5f, 0, -3)) == Approx(1.1180f).epsilon(0.001f));
}

TEST_CASE("a cone is symmetric around its axis") {
	const ZoneShape zone = ZoneShape::cone(Vec3(), Mat3(), 1.0f, 2.0f);
	const float a = distance_to(zone, Vec3(1, 0, -1));
	CHECK(distance_to(zone, Vec3(0, 1, -1)) == Approx(a));
	CHECK(distance_to(zone, Vec3(-0.7071f, 0.7071f, -1)) == Approx(a).epsilon(0.001f));
}

TEST_CASE("a cone follows the node's forward axis") {
	const Mat3 basis = compose(rot_y(70), compose(rot_x(20), rot_z(10)));
	const Vec3 apex(5, 1, -3);
	const ZoneShape zone = ZoneShape::cone(apex, basis, 1.0f, 2.0f);
	const Vec3 axis = basis.forward();

	CHECK(distance_to(zone, apex + axis * 1.5f) == Approx(0.0f));
	CHECK(distance_to(zone, apex - axis * 0.3f) == Approx(0.3f));
	CHECK(distance_to(zone, apex + axis * 2.5f) == Approx(0.5f).epsilon(0.001f));
}

TEST_CASE("a cone zone blends linearly outside") {
	const ZoneShape zone = ZoneShape::cone(Vec3(), Mat3(), 1.0f, 2.0f);
	CHECK(environment_factor(zone, 1.0f, Vec3(0, 0, -1)) == Approx(1.0f));
	CHECK(environment_factor(zone, 1.0f, Vec3(0, 0, -2.5f)) == Approx(0.5f));
	CHECK(environment_factor(zone, 1.0f, Vec3(0, 0, 1.5f)) == Approx(0.0f));
}

TEST_CASE("degenerate cones do not divide by zero") {
	const ZoneShape flat = ZoneShape::cone(Vec3(), Mat3(), 1.0f, 0.0f);
	CHECK(std::isfinite(distance_to(flat, Vec3(0.1f, 0.1f, 0.1f))));

	const ZoneShape thin = ZoneShape::cone(Vec3(), Mat3(), 0.0f, 2.0f);
	CHECK(distance_to(thin, Vec3(0, 0, -1)) == Approx(0.0f));
	CHECK(distance_to(thin, Vec3(0.3f, 0, -1)) == Approx(0.3f));
}

TEST_CASE("degenerate shapes never produce NaN") {
	const Vec3 points[] = { Vec3(), Vec3(0.1f, 0.2f, 0.3f), Vec3(5, -5, 5) };
	const ZoneShape zones[] = {
		ZoneShape::box(Vec3(), Mat3(), Vec3()),
		ZoneShape::sphere(Vec3(), 0.0f),
		ZoneShape::cone(Vec3(), Mat3(), 0.0f, 0.0f),
		ZoneShape::capsule(Vec3(), Mat3(), 0.0f, 0.0f),
	};
	for (const ZoneShape &zone : zones) {
		for (const Vec3 &p : points) {
			CHECK(std::isfinite(distance_to(zone, p)));
			CHECK(std::isfinite(environment_factor(zone, 1.0f, p)));
			CHECK(std::isfinite(environment_factor(zone, 0.0f, p)));
			CHECK(std::isfinite(environment_factor(zone, -1.0f, p)));
		}
	}
}

TEST_CASE("basis converts between local and world and exposes forward and up") {
	const Mat3 basis = rot_y(90);
	const Vec3 p(1, 2, 3);
	CHECK(dist(basis.to_local(basis.to_world(p)), p) == Approx(0.0f).epsilon(1e-5));
	CHECK(Mat3().forward() == Vec3(0, 0, -1));
	CHECK(Mat3().up() == Vec3(0, 1, 0));
	CHECK(Vec3(3, 4, 0).length() == Approx(5.0f));
	CHECK(Vec3().normalized() == Vec3());
}
