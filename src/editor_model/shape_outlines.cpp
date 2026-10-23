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

#include "editor_model/shape_outlines.h"

#include <algorithm>
#include <cmath>

namespace amplitude_godot::editor_model {

using spatial::Mat3;
using spatial::Vec2;
using spatial::Vec3;
using spatial::ZoneKind;
using spatial::ZoneShape;

namespace {

constexpr float kPi = 3.14159265358979323846f;
constexpr int kArcSegments = kCircleSegments / 2;
constexpr int kConeSpokeStep = 3;

Vec3 at_angle(const Vec3 &p_center, const Vec3 &p_u, const Vec3 &p_v, float p_radius, float p_angle) {
	return p_center + p_u * (std::cos(p_angle) * p_radius) + p_v * (std::sin(p_angle) * p_radius);
}

// A closed circle of p_radius in the plane spanned by p_u and p_v.
void add_circle(std::vector<Segment3> &r_out, const Vec3 &p_center, const Vec3 &p_u, const Vec3 &p_v, float p_radius) {
	for (int i = 0; i < kCircleSegments; ++i) {
		const float a0 = 2.0f * kPi * static_cast<float>(i) / kCircleSegments;
		const float a1 = 2.0f * kPi * static_cast<float>(i + 1) / kCircleSegments;
		r_out.push_back({ at_angle(p_center, p_u, p_v, p_radius, a0), at_angle(p_center, p_u, p_v, p_radius, a1) });
	}
}

// A half circle from p_start_angle over pi, in kArcSegments steps.
void add_half_arc(std::vector<Segment3> &r_out, const Vec3 &p_center, const Vec3 &p_u, const Vec3 &p_v, float p_radius, float p_start_angle) {
	for (int i = 0; i < kArcSegments; ++i) {
		const float a0 = p_start_angle + kPi * static_cast<float>(i) / kArcSegments;
		const float a1 = p_start_angle + kPi * static_cast<float>(i + 1) / kArcSegments;
		r_out.push_back({ at_angle(p_center, p_u, p_v, p_radius, a0), at_angle(p_center, p_u, p_v, p_radius, a1) });
	}
}

Vec2 project(const Vec3 &p_point) {
	return { p_point.x, p_point.z };
}

std::vector<Segment3> outline_box(const ZoneShape &p_shape) {
	const Vec3 &h = p_shape.extents;
	if (h.x <= 0.0f || h.y <= 0.0f || h.z <= 0.0f) {
		return {};
	}
	Vec3 corners[8];
	for (int i = 0; i < 8; ++i) {
		const Vec3 local((i & 1) ? h.x : -h.x, (i & 2) ? h.y : -h.y, (i & 4) ? h.z : -h.z);
		corners[i] = p_shape.center + p_shape.basis.to_world(local);
	}
	std::vector<Segment3> out;
	out.reserve(12);
	for (int i = 0; i < 8; ++i) {
		for (int bit = 1; bit <= 4; bit <<= 1) {
			if ((i & bit) == 0) {
				out.push_back({ corners[i], corners[i | bit] });
			}
		}
	}
	return out;
}

std::vector<Segment3> outline_sphere(const ZoneShape &p_shape) {
	const float r = p_shape.extents.x;
	if (r <= 0.0f) {
		return {};
	}
	const Mat3 &b = p_shape.basis;
	std::vector<Segment3> out;
	out.reserve(3 * kCircleSegments);
	add_circle(out, p_shape.center, b.x_axis, b.y_axis, r);
	add_circle(out, p_shape.center, b.y_axis, b.z_axis, r);
	add_circle(out, p_shape.center, b.z_axis, b.x_axis, r);
	return out;
}

std::vector<Segment3> outline_capsule(const ZoneShape &p_shape) {
	const float r = p_shape.extents.x;
	const float hh = p_shape.extents.y;
	if (r <= 0.0f || hh <= 0.0f) {
		return {};
	}
	const Mat3 &b = p_shape.basis;
	const Vec3 up = b.up();
	const float core = std::max(0.0f, hh - r);
	const Vec3 top = p_shape.center + up * core;
	const Vec3 bottom = p_shape.center - up * core;
	std::vector<Segment3> out;
	out.reserve(2 * kCircleSegments + 4 + 4 * kArcSegments);
	add_circle(out, top, b.x_axis, b.z_axis, r);
	add_circle(out, bottom, b.x_axis, b.z_axis, r);
	const Vec3 side[4] = { b.x_axis, -b.x_axis, b.z_axis, -b.z_axis };
	for (const Vec3 &s : side) {
		out.push_back({ top + s * r, bottom + s * r });
	}
	// Caps: half circles from the +side to the -side over the pole, and the mirrored ones below.
	add_half_arc(out, top, b.x_axis, up, r, 0.0f);
	add_half_arc(out, top, b.z_axis, up, r, 0.0f);
	add_half_arc(out, bottom, b.x_axis, up, r, kPi);
	add_half_arc(out, bottom, b.z_axis, up, r, kPi);
	return out;
}

std::vector<Segment3> outline_cone(const ZoneShape &p_shape) {
	const float r = p_shape.extents.x;
	const float h = p_shape.extents.y;
	if (r <= 0.0f || h <= 0.0f) {
		return {};
	}
	const Mat3 &b = p_shape.basis;
	const Vec3 rim_center = p_shape.center + b.forward() * h;
	std::vector<Segment3> out;
	out.reserve(kCircleSegments + kCircleSegments / kConeSpokeStep);
	add_circle(out, rim_center, b.x_axis, b.y_axis, r);
	for (int i = 0; i < kCircleSegments; i += kConeSpokeStep) {
		out.push_back({ p_shape.center, out[static_cast<size_t>(i)].a });
	}
	return out;
}

} // namespace

std::vector<Segment3> outline_3d(const ZoneShape &p_shape) {
	switch (p_shape.kind) {
		case ZoneKind::Box:
			return outline_box(p_shape);
		case ZoneKind::Sphere:
			return outline_sphere(p_shape);
		case ZoneKind::Capsule:
			return outline_capsule(p_shape);
		case ZoneKind::Cone:
			return outline_cone(p_shape);
	}
	return {};
}

std::vector<Segment2> outline_2d(const ZoneShape &p_shape) {
	const Mat3 &b = p_shape.basis;
	std::vector<Segment2> out;
	switch (p_shape.kind) {
		case ZoneKind::Box: {
			const float w = p_shape.extents.x;
			const float l = p_shape.extents.z;
			if (w <= 0.0f || l <= 0.0f) {
				return {};
			}
			const Vec3 xw = b.x_axis * w;
			const Vec3 zl = b.z_axis * l;
			const Vec2 c[4] = {
				project(p_shape.center - xw - zl),
				project(p_shape.center + xw - zl),
				project(p_shape.center + xw + zl),
				project(p_shape.center - xw + zl),
			};
			for (int i = 0; i < 4; ++i) {
				out.push_back({ c[i], c[(i + 1) % 4] });
			}
			return out;
		}
		case ZoneKind::Sphere:
		case ZoneKind::Capsule: {
			const float r = p_shape.extents.x;
			if (r <= 0.0f) {
				return {};
			}
			std::vector<Segment3> ring;
			add_circle(ring, p_shape.center, Vec3(1, 0, 0), Vec3(0, 0, 1), r);
			for (const Segment3 &s : ring) {
				out.push_back({ project(s.a), project(s.b) });
			}
			return out;
		}
		case ZoneKind::Cone: {
			const float r = p_shape.extents.x;
			const float h = p_shape.extents.y;
			if (r <= 0.0f || h <= 0.0f) {
				return {};
			}
			const Vec2 apex = project(p_shape.center);
			const Vec3 base = p_shape.center + b.forward() * h;
			const Vec2 left = project(base - b.x_axis * r);
			const Vec2 right = project(base + b.x_axis * r);
			out.push_back({ apex, left });
			out.push_back({ apex, right });
			out.push_back({ left, right });
			return out;
		}
	}
	return {};
}

std::optional<ZoneShape> attenuation_zone(const AttenuationShape &p_shape, bool p_outer, float p_units_per_meter) {
	const std::vector<float> &v = p_outer ? p_shape.outer : p_shape.inner;
	const float k = p_units_per_meter;
	switch (p_shape.kind) {
		case AttenuationKind::Sphere:
			if (v.size() < 1) {
				return std::nullopt;
			}
			return ZoneShape::sphere(Vec3(), v[0] * k);
		case AttenuationKind::Box:
			if (v.size() < 3) {
				return std::nullopt;
			}
			return ZoneShape::box(Vec3(), Mat3(), Vec3(v[0] * k, v[1] * k, v[2] * k));
		case AttenuationKind::Capsule:
			if (v.size() < 2) {
				return std::nullopt;
			}
			return ZoneShape::capsule(Vec3(), Mat3(), v[0] * k, v[1] * k);
		case AttenuationKind::Cone:
			if (v.size() < 2) {
				return std::nullopt;
			}
			return ZoneShape::cone(Vec3(), Mat3(), v[0] * k, v[1] * k);
	}
	return std::nullopt;
}

std::optional<ZoneShape> blend_shell(const ZoneShape &p_inner, float p_blend) {
	if (p_blend <= 0.0f || p_inner.kind == ZoneKind::Cone) {
		return std::nullopt;
	}
	ZoneShape shell = p_inner;
	switch (p_inner.kind) {
		case ZoneKind::Box:
			shell.extents = p_inner.extents + Vec3(p_blend, p_blend, p_blend);
			break;
		case ZoneKind::Sphere:
			shell.extents.x += p_blend;
			break;
		case ZoneKind::Capsule:
			shell.extents.x += p_blend;
			shell.extents.y += p_blend;
			break;
		case ZoneKind::Cone:
			return std::nullopt;
	}
	return shell;
}

Vec3 unscale(const Vec3 &p_point, const Vec3 &p_scale) {
	return { p_point.x / p_scale.x, p_point.y / p_scale.y, p_point.z / p_scale.z };
}

} // namespace amplitude_godot::editor_model
