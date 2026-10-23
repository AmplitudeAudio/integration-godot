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

#include <algorithm>
#include <cmath>
#include <vector>

#include "editor_model/shape_outlines.h"

using namespace amplitude_godot::editor_model;
using namespace amplitude_godot::spatial;

namespace {

constexpr float kEps = 1e-4f;

// basis_to_spatial_2d(0), reproduced by hand: forward = +X, up = +Y, basis x = +Z.
Mat3 basis_2d() {
	Mat3 b;
	b.z_axis = Vec3(-1, 0, 0);
	b.y_axis = Vec3(0, 1, 0);
	b.x_axis = b.y_axis.cross(b.z_axis);
	return b;
}

float dist_to_axis_segment(const Vec3 &p_p, const Vec3 &p_c, const Vec3 &p_axis, float p_half) {
	const float t = std::clamp((p_p - p_c).dot(p_axis), -p_half, p_half);
	return (p_p - (p_c + p_axis * t)).length();
}

} // namespace

TEST_CASE("outline_3d segment counts") {
	const Vec3 c(1, 2, 3);
	CHECK(outline_3d(ZoneShape::box(c, Mat3(), Vec3(1, 2, 3))).size() == 12);
	CHECK(outline_3d(ZoneShape::sphere(c, 2)).size() == 72);
	CHECK(outline_3d(ZoneShape::capsule(c, Mat3(), 1, 3)).size() == 100);
	CHECK(outline_3d(ZoneShape::cone(c, Mat3(), 1, 2)).size() == 32);
}

TEST_CASE("sphere endpoints lie on the sphere") {
	const Vec3 c(1, 2, 3);
	for (const Segment3 &s : outline_3d(ZoneShape::sphere(c, 2.5f))) {
		CHECK(std::abs((s.a - c).length() - 2.5f) < kEps);
		CHECK(std::abs((s.b - c).length() - 2.5f) < kEps);
	}
}

TEST_CASE("capsule endpoints lie at r from the core segment") {
	const Vec3 c(0, 1, 0);
	const float r = 1.0f, hh = 3.0f;
	for (const Segment3 &s : outline_3d(ZoneShape::capsule(c, Mat3(), r, hh))) {
		CHECK(std::abs(dist_to_axis_segment(s.a, c, Vec3(0, 1, 0), hh - r) - r) < kEps);
		CHECK(std::abs(dist_to_axis_segment(s.b, c, Vec3(0, 1, 0), hh - r) - r) < kEps);
	}
}

TEST_CASE("cone rim sits at depth h along forward") {
	const Vec3 apex(1, 1, 1);
	const float r = 2.0f, h = 5.0f;
	const Mat3 basis;
	CHECK(basis.forward() == Vec3(0, 0, -1));
	const std::vector<Segment3> segs = outline_3d(ZoneShape::cone(apex, basis, r, h));
	int rim = 0, spokes = 0;
	for (const Segment3 &s : segs) {
		if (s.a == apex) {
			++spokes;
			const Vec3 d = s.b - apex;
			CHECK(std::abs(d.dot(basis.forward()) - h) < kEps);
			continue;
		}
		++rim;
		for (const Vec3 &p : { s.a, s.b }) {
			const Vec3 d = p - apex;
			CHECK(std::abs(d.dot(basis.forward()) - h) < kEps);
			CHECK(std::abs((d - basis.forward() * h).length() - r) < kEps);
		}
	}
	CHECK(rim == 24);
	CHECK(spokes == 8);
}

TEST_CASE("box corners equal plus or minus half") {
	const Vec3 half(1, 2, 3);
	for (const Segment3 &s : outline_3d(ZoneShape::box(Vec3(), Mat3(), half))) {
		for (const Vec3 &p : { s.a, s.b }) {
			CHECK(std::abs(std::abs(p.x) - 1) < kEps);
			CHECK(std::abs(std::abs(p.y) - 2) < kEps);
			CHECK(std::abs(std::abs(p.z) - 3) < kEps);
		}
	}
}

TEST_CASE("degenerate sizes give no segments") {
	CHECK(outline_3d(ZoneShape::box(Vec3(), Mat3(), Vec3(1, 0, 1))).empty());
	CHECK(outline_3d(ZoneShape::sphere(Vec3(), 0)).empty());
	CHECK(outline_3d(ZoneShape::capsule(Vec3(), Mat3(), 0, 1)).empty());
	CHECK(outline_3d(ZoneShape::capsule(Vec3(), Mat3(), 1, 0)).empty());
	CHECK(outline_3d(ZoneShape::cone(Vec3(), Mat3(), 1, 0)).empty());
	CHECK(outline_3d(ZoneShape::cone(Vec3(), Mat3(), -1, 1)).empty());
	CHECK(outline_2d(ZoneShape::box(Vec3(), basis_2d(), Vec3(1, 1, 0))).empty());
	CHECK(outline_2d(ZoneShape::sphere(Vec3(), 0)).empty());
	CHECK(outline_2d(ZoneShape::cone(Vec3(), basis_2d(), 0, 1)).empty());
}

TEST_CASE("2D cone points along +X") {
	const std::vector<Segment2> segs = outline_2d(ZoneShape::cone(Vec3(), basis_2d(), 2, 5));
	REQUIRE(segs.size() == 3);
	// The base edge is the segment not touching the apex.
	const Segment2 *base = nullptr;
	for (const Segment2 &s : segs) {
		if (!(s.a.x == 0 && s.a.y == 0) && !(s.b.x == 0 && s.b.y == 0)) {
			base = &s;
		}
	}
	REQUIRE(base != nullptr);
	CHECK(std::abs((base->a.x + base->b.x) * 0.5f - 5.0f) < kEps);
	CHECK(std::abs((base->a.y + base->b.y) * 0.5f) < kEps);
	CHECK(std::abs(std::abs(base->a.y - base->b.y) - 4.0f) < kEps);
}

TEST_CASE("2D box is a rectangle") {
	// half x (width) 1 along 2D +Y, half z (length) 3 along 2D +X.
	const std::vector<Segment2> segs = outline_2d(ZoneShape::box(Vec3(), basis_2d(), Vec3(1, 7, 3)));
	REQUIRE(segs.size() == 4);
	for (const Segment2 &s : segs) {
		for (const Vec2 &p : { s.a, s.b }) {
			CHECK(std::abs(std::abs(p.x) - 3) < kEps);
			CHECK(std::abs(std::abs(p.y) - 1) < kEps);
		}
	}
}

TEST_CASE("2D sphere and capsule are circles") {
	for (const ZoneShape &z : { ZoneShape::sphere(Vec3(1, 0, 2), 2), ZoneShape::capsule(Vec3(1, 0, 2), basis_2d(), 2, 5) }) {
		const std::vector<Segment2> segs = outline_2d(z);
		REQUIRE(segs.size() == 24);
		for (const Segment2 &s : segs) {
			CHECK(std::abs(std::hypot(s.a.x - 1, s.a.y - 2) - 2) < kEps);
			CHECK(std::abs(std::hypot(s.b.x - 1, s.b.y - 2) - 2) < kEps);
		}
	}
}

TEST_CASE("attenuation_zone") {
	AttenuationShape sphere{ AttenuationKind::Sphere, { 1.0f }, { 2.0f } };
	auto z = attenuation_zone(sphere, false, 100.0f);
	REQUIRE(z.has_value());
	CHECK(z->kind == ZoneKind::Sphere);
	CHECK(z->extents.x == doctest::Approx(100.0f));
	z = attenuation_zone(sphere, true, 100.0f);
	CHECK(z->extents.x == doctest::Approx(200.0f));

	AttenuationShape box{ AttenuationKind::Box, { 1, 2, 3 }, { 4, 5, 6 } };
	z = attenuation_zone(box, true, 10.0f);
	REQUIRE(z.has_value());
	CHECK(z->kind == ZoneKind::Box);
	CHECK(z->extents == Vec3(40, 50, 60));

	AttenuationShape cap{ AttenuationKind::Capsule, { 1, 3 }, { 2, 4 } };
	z = attenuation_zone(cap, false, 2.0f);
	CHECK(z->kind == ZoneKind::Capsule);
	CHECK(z->extents.x == doctest::Approx(2.0f));
	CHECK(z->extents.y == doctest::Approx(6.0f));

	AttenuationShape cone{ AttenuationKind::Cone, { 1, 3 }, { 2, 4 } };
	z = attenuation_zone(cone, true, 1.0f);
	CHECK(z->kind == ZoneKind::Cone);
	CHECK(z->extents.x == doctest::Approx(2.0f));
	CHECK(z->extents.y == doctest::Approx(4.0f));

	CHECK_FALSE(attenuation_zone(AttenuationShape{ AttenuationKind::Box, { 1, 2 }, { 1, 2 } }, false, 1.0f).has_value());
	CHECK_FALSE(attenuation_zone(AttenuationShape{ AttenuationKind::Sphere, {}, {} }, false, 1.0f).has_value());
}

TEST_CASE("blend_shell") {
	auto b = blend_shell(ZoneShape::box(Vec3(1, 1, 1), Mat3(), Vec3(1, 2, 3)), 0.5f);
	REQUIRE(b.has_value());
	CHECK(b->extents == Vec3(1.5f, 2.5f, 3.5f));
	CHECK(b->center == Vec3(1, 1, 1));
	b = blend_shell(ZoneShape::sphere(Vec3(), 2), 1);
	CHECK(b->extents.x == doctest::Approx(3.0f));
	b = blend_shell(ZoneShape::capsule(Vec3(), Mat3(), 1, 3), 2);
	CHECK(b->extents.x == doctest::Approx(3.0f));
	CHECK(b->extents.y == doctest::Approx(5.0f));
	CHECK_FALSE(blend_shell(ZoneShape::cone(Vec3(), Mat3(), 1, 2), 1).has_value());
	CHECK_FALSE(blend_shell(ZoneShape::sphere(Vec3(), 2), 0).has_value());
	CHECK_FALSE(blend_shell(ZoneShape::sphere(Vec3(), 2), -1).has_value());
}

TEST_CASE("unscale divides component-wise") {
	CHECK(unscale(Vec3(2, 4, 6), Vec3(2, 1, 0.5f)) == Vec3(1, 4, 12));
}
