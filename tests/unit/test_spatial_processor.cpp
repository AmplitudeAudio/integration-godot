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

#include "spatial/spatial_world.h"

#include <map>

using namespace amplitude_godot::spatial;
using doctest::Approx;

namespace {
struct FakeTarget : SpatialTarget {
	Vec3 location;
	uint64_t room = 0;
	std::map<uint64_t, float> factors;
	int room_writes = 0;
	int factor_writes = 0;
	// Invoked on every apply, to exercise removal from a callback.
	void (*on_apply)(FakeTarget &) = nullptr;

	Vec3 spatial_location() const override { return location; }
	void apply_room(uint64_t p_id) override {
		room = p_id;
		room_writes++;
		if (on_apply) {
			on_apply(*this);
		}
	}
	void apply_environment_factor(uint64_t p_id, float p_f) override {
		factors[p_id] = p_f;
		factor_writes++;
	}
};

OrientedBox make_box(Vec3 p_center, float p_half) {
	OrientedBox box;
	box.center = p_center;
	box.half_extents = Vec3(p_half, p_half, p_half);
	return box;
}

RoomCandidate room(uint64_t p_id, Vec3 p_center, float p_half) {
	RoomCandidate r;
	r.id = p_id;
	r.box = make_box(p_center, p_half);
	return r;
}

EnvironmentCandidate sphere_env(uint64_t p_id, float p_radius, float p_blend) {
	EnvironmentCandidate e;
	e.id = p_id;
	e.zone = ZoneShape::sphere(Vec3(), p_radius);
	e.blend = p_blend;
	return e;
}
} // namespace

TEST_CASE("a target gets the room it stands in") {
	SpatialProcessor p;
	FakeTarget t;
	p.add_target(&t);
	p.set_world({ room(5, Vec3(), 100) }, {});
	p.update(true, true);
	CHECK(t.room == 5);
}

TEST_CASE("an invalidated room is applied again with the same world") {
	SpatialProcessor p;
	FakeTarget t;
	p.add_target(&t);
	p.set_world({ room(7, Vec3(), 100) }, {});
	p.update(true, true);
	CHECK(t.room_writes == 1);
	p.update(true, true);
	CHECK(t.room_writes == 1);
	p.invalidate_room(8);
	p.update(true, true);
	CHECK(t.room_writes == 1);
	p.invalidate_room(7);
	p.update(true, true);
	CHECK(t.room == 7);
	CHECK(t.room_writes == 2);
}

TEST_CASE("leaving a room clears it") {
	SpatialProcessor p;
	FakeTarget t;
	p.add_target(&t);
	p.set_world({ room(5, Vec3(), 100) }, {});
	p.update(true, true);
	t.location = Vec3(1000, 0, 0);
	p.update(true, true);
	CHECK(t.room == 0);
}

TEST_CASE("environment factors follow the target") {
	SpatialProcessor p;
	FakeTarget t;
	p.add_target(&t);
	p.set_world({}, { sphere_env(9, 1.0f, 1.0f) });
	p.update(true, true);
	CHECK(t.factors[9] == Approx(1.0f));

	t.location = Vec3(1.5f, 0, 0);
	p.update(true, true);
	CHECK(t.factors[9] == Approx(0.5f));
}

TEST_CASE("an idle target costs nothing") {
	SpatialProcessor p;
	FakeTarget t;
	p.add_target(&t);
	p.set_world({ room(5, Vec3(), 100) }, { sphere_env(9, 100, 0) });
	p.update(true, true);
	const int rw = t.room_writes, fw = t.factor_writes;
	p.update(true, true);
	CHECK(p.last_updated_count() == 0);
	CHECK(t.room_writes == rw);
	CHECK(t.factor_writes == fw);
}

TEST_CASE("movement under the threshold stays idle, over it recomputes") {
	SpatialProcessor p;
	FakeTarget t;
	p.add_target(&t);
	p.set_world({ room(5, Vec3(), 100) }, {});
	p.update(true, true);
	t.location = Vec3(0.005f, 0, 0);
	p.update(true, true);
	CHECK(p.last_updated_count() == 0);
	t.location = Vec3(0.5f, 0, 0);
	p.update(true, true);
	CHECK(p.last_updated_count() == 1);
}

TEST_CASE("slow movement under the threshold per update still adds up to a recompute") {
	SpatialProcessor p;
	FakeTarget t;
	p.add_target(&t);
	p.set_world({ room(5, Vec3(), 1) }, {});
	t.location = Vec3(0.995f, 0, 0);
	p.update(true, true);
	REQUIRE(t.room == 5);

	// Each step is under the threshold; the distance from the last recompute is not.
	for (int i = 1; i <= 5; i++) {
		t.location = Vec3(0.995f + 0.006f * i, 0, 0);
		p.update(true, true);
	}
	CHECK(t.room == 0);
}

TEST_CASE("a world change recomputes everyone once") {
	SpatialProcessor p;
	FakeTarget a, b;
	p.add_target(&a);
	p.add_target(&b);
	p.set_world({}, {});
	p.update(true, true);

	p.set_world({ room(3, Vec3(), 100) }, {});
	p.update(true, true);
	CHECK(p.last_updated_count() == 2);
	CHECK(a.room == 3);
	CHECK(b.room == 3);

	p.update(true, true);
	CHECK(p.last_updated_count() == 0);
}

TEST_CASE("a removed environment is zeroed once") {
	SpatialProcessor p;
	FakeTarget t;
	p.add_target(&t);
	p.set_world({}, { sphere_env(9, 100, 0) });
	p.update(true, true);
	REQUIRE(t.factors[9] == Approx(1.0f));

	p.set_world({}, {});
	p.update(true, true);
	CHECK(t.factors[9] == Approx(0.0f));

	const int writes = t.factor_writes;
	p.set_world({}, {});
	p.update(true, true);
	CHECK(t.factor_writes == writes);
}

TEST_CASE("an initial zero factor is never pushed") {
	SpatialProcessor p;
	FakeTarget t;
	t.location = Vec3(1000, 0, 0);
	p.add_target(&t);
	p.set_world({}, { sphere_env(9, 1, 0) });
	p.update(true, true);
	CHECK(t.factor_writes == 0);
}

TEST_CASE("a disabled part applies nothing and applies later when enabled") {
	SpatialProcessor p;
	FakeTarget t;
	p.add_target(&t);
	p.set_world({ room(5, Vec3(), 100) }, { sphere_env(9, 100, 0) });

	p.update(false, false);
	CHECK(t.room_writes == 0);
	CHECK(t.factor_writes == 0);

	p.update(true, false);
	CHECK(t.room == 5);
	CHECK(t.factor_writes == 0);

	p.update(true, true);
	CHECK(t.factors[9] == Approx(1.0f));
}

TEST_CASE("a removed target is never touched again") {
	SpatialProcessor p;
	FakeTarget t;
	p.add_target(&t);
	p.remove_target(&t);
	p.set_world({ room(5, Vec3(), 100) }, {});
	p.update(true, true);
	CHECK(t.room_writes == 0);
	CHECK(p.target_count() == 0);
}

TEST_CASE("removing a target from inside an update callback is safe") {
	SpatialProcessor p;
	FakeTarget a, b;
	static SpatialProcessor *s_p;
	static FakeTarget *s_b;
	s_p = &p;
	s_b = &b;
	a.on_apply = [](FakeTarget &p_self) {
		s_p->remove_target(&p_self);
		s_p->remove_target(s_b);
	};
	p.add_target(&a);
	p.add_target(&b);
	p.set_world({ room(5, Vec3(), 100) }, { sphere_env(9, 100, 0) });
	p.update(true, true);
	CHECK(a.room_writes == 1);
	CHECK(b.room_writes == 0);
	CHECK(b.factor_writes == 0);
	CHECK(a.factor_writes == 0);
	CHECK(p.target_count() == 0);
}

TEST_CASE("duplicate add is ignored and clear drops targets") {
	SpatialProcessor p;
	FakeTarget t;
	p.add_target(&t);
	p.add_target(&t);
	p.add_target(nullptr);
	CHECK(p.target_count() == 1);
	p.clear();
	CHECK(p.target_count() == 0);
}

TEST_CASE("set_room twice updates in place and keeps order") {
	SpatialWorld w;
	w.set_room(1, make_box(Vec3(), 1));
	w.set_room(2, make_box(Vec3(), 1));
	w.set_room(1, make_box(Vec3(0.1f, 0, 0), 1));
	CHECK(w.room_count() == 2);

	SpatialProcessor p;
	FakeTarget t;
	t.location = Vec3(0.5f, 0, 0);
	p.add_target(&t);
	w.rebuild(p);
	p.update(true, true);
	CHECK(t.room == 1);
}

TEST_CASE("world remove marks dirty and rebuild clears it") {
	SpatialWorld w;
	CHECK_FALSE(w.dirty());
	w.set_room(1, make_box(Vec3(), 1));
	w.set_environment(2, ZoneShape::sphere(Vec3(), 1), 0);
	CHECK(w.dirty());

	SpatialProcessor p;
	w.rebuild(p);
	CHECK_FALSE(w.dirty());

	w.remove_room(1);
	CHECK(w.dirty());
	w.rebuild(p);
	w.remove_environment(2);
	CHECK(w.dirty());
	CHECK(w.room_count() == 0);
	CHECK(w.environment_count() == 0);
	w.rebuild(p);
	CHECK_FALSE(w.dirty());
}

TEST_CASE("an idle target costs nothing with rooms disabled") {
	SpatialProcessor p;
	FakeTarget t;
	p.add_target(&t);
	p.set_world({ room(5, Vec3(), 100) }, { sphere_env(9, 100, 0) });
	p.update(false, true);
	CHECK(p.last_updated_count() == 1);
	CHECK(t.factors[9] == Approx(1.0f));
	CHECK(t.room_writes == 0);
	p.update(false, true);
	CHECK(p.last_updated_count() == 0);

	// The disabled part still applies once it is enabled.
	p.update(true, true);
	CHECK(t.room == 5);
}

TEST_CASE("an idle target costs nothing with environments disabled") {
	SpatialProcessor p;
	FakeTarget t;
	p.add_target(&t);
	p.set_world({ room(5, Vec3(), 100) }, { sphere_env(9, 100, 0) });
	p.update(true, false);
	CHECK(p.last_updated_count() == 1);
	CHECK(t.room == 5);
	CHECK(t.factor_writes == 0);
	p.update(true, false);
	CHECK(p.last_updated_count() == 0);

	p.update(true, true);
	CHECK(t.factors[9] == Approx(1.0f));
}
