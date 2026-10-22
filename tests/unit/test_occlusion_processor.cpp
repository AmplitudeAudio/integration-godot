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

#include "spatial/occlusion_processor.h"

#include <vector>

using namespace amplitude_godot::spatial;
using doctest::Approx;

namespace {

struct FakeSource : OcclusionSource {
	ObstructionMode mode = ObstructionMode::SingleRay;
	bool active = true;
	Vec3 location = Vec3(1, 0, 0);
	float obstruction = 0.0f;
	float occlusion = 0.0f;
	int applied = 0;
	std::function<void()> on_apply;

	Vec3 occlusion_location() const override { return location; }
	ObstructionMode obstruction_mode() const override { return mode; }
	bool is_occlusion_active() const override { return active; }
	void apply_occlusion(float p_obstruction, float p_occlusion) override {
		obstruction = p_obstruction;
		occlusion = p_occlusion;
		applied++;
		if (on_apply) {
			on_apply();
		}
	}
};

OcclusionSettings instant() {
	OcclusionSettings s;
	s.attack_time = 0.0f;
	s.release_time = 0.0f;
	s.ray_budget_per_frame = 100;
	s.indirect_ray_count = 4;
	s.max_distance = 50.0f;
	return s;
}

// Everything between the source and the origin is solid; paths to anywhere else are open.
float direct_blocked_only(OcclusionSource &, const Vec3 &, const Vec3 &p_to) {
	return (p_to.x == 0.0f && p_to.y == 0.0f && p_to.z == 0.0f) ? 0.8f : 0.0f;
}

float always_blocked(OcclusionSource &, const Vec3 &, const Vec3 &) { return 0.8f; }

const Vec3 kOrigin;

} // namespace

TEST_CASE("a blocked direct path with an open detour obstructs") {
	OcclusionProcessor processor;
	FakeSource source;
	source.mode = ObstructionMode::MultipleRays;
	processor.add_source(&source);
	for (int i = 0; i < 8; i++) {
		processor.update(&kOrigin, 0.016f, instant(), direct_blocked_only);
	}
	CHECK(source.obstruction == Approx(0.8f));
	CHECK(source.occlusion == Approx(0.0f));
}

TEST_CASE("everything blocked occludes") {
	OcclusionProcessor processor;
	FakeSource source;
	source.mode = ObstructionMode::MultipleRays;
	processor.add_source(&source);
	for (int i = 0; i < 8; i++) {
		processor.update(&kOrigin, 0.016f, instant(), always_blocked);
	}
	CHECK(source.obstruction == Approx(0.0f));
	CHECK(source.occlusion == Approx(0.8f));
}

TEST_CASE("single ray mode costs one ray and never occludes") {
	OcclusionProcessor processor;
	FakeSource source;
	processor.add_source(&source);
	processor.update(&kOrigin, 0.016f, instant(), always_blocked);
	CHECK(processor.last_ray_count() == 1);
	CHECK(source.obstruction == Approx(0.8f));
	CHECK(source.occlusion == Approx(0.0f));
}

TEST_CASE("multiple rays mode costs two rays per update") {
	OcclusionProcessor processor;
	FakeSource source;
	source.mode = ObstructionMode::MultipleRays;
	processor.add_source(&source);
	processor.update(&kOrigin, 0.016f, instant(), always_blocked);
	CHECK(processor.last_ray_count() == 2);
}

TEST_CASE("inactive, disabled and distant sources cost nothing") {
	OcclusionProcessor processor;
	FakeSource inactive_source, none_source, far_source;
	inactive_source.active = false;
	none_source.mode = ObstructionMode::None;
	far_source.location = Vec3(999, 0, 0);
	processor.add_source(&inactive_source);
	processor.add_source(&none_source);
	processor.add_source(&far_source);
	processor.update(&kOrigin, 0.016f, instant(), always_blocked);
	CHECK(processor.last_ray_count() == 0);
}

TEST_CASE("the ray budget is respected and nobody starves") {
	OcclusionProcessor processor;
	FakeSource a, b, c;
	a.location = Vec3(1, 0, 0);
	b.location = Vec3(2, 0, 0);
	c.location = Vec3(3, 0, 0);
	processor.add_source(&a);
	processor.add_source(&b);
	processor.add_source(&c);

	OcclusionSettings settings = instant();
	settings.ray_budget_per_frame = 2;

	processor.update(&kOrigin, 0.016f, settings, always_blocked);
	CHECK(processor.last_ray_count() == 2);
	CHECK(c.applied == 0);

	processor.update(&kOrigin, 0.016f, settings, always_blocked);
	CHECK(c.applied > 0); // the one skipped in frame one is served in frame two
}

TEST_CASE("smoothing uses attack and release between casts") {
	OcclusionProcessor processor;
	FakeSource source;
	processor.add_source(&source);

	OcclusionSettings settings = instant();
	settings.attack_time = 0.5f;
	settings.release_time = 0.5f;

	processor.update(&kOrigin, 0.1f, settings, always_blocked);
	CHECK(source.obstruction > 0.0f);
	CHECK(source.obstruction < 0.8f);
}

TEST_CASE("a source that goes inactive is released to zero") {
	OcclusionProcessor processor;
	FakeSource source;
	processor.add_source(&source);
	processor.update(&kOrigin, 0.016f, instant(), always_blocked);
	REQUIRE(source.obstruction > 0.0f);

	source.active = false;
	processor.update(&kOrigin, 0.016f, instant(), always_blocked);
	CHECK(source.obstruction == Approx(0.0f));
}

TEST_CASE("unchanged values are not rewritten") {
	OcclusionProcessor processor;
	FakeSource source;
	processor.add_source(&source);
	processor.update(&kOrigin, 0.016f, instant(), always_blocked);
	const int applied = source.applied;
	processor.update(&kOrigin, 0.016f, instant(), always_blocked);
	CHECK(source.applied == applied);
}

TEST_CASE("a removed source is never touched again") {
	OcclusionProcessor processor;
	FakeSource source;
	processor.add_source(&source);
	processor.remove_source(&source);
	processor.update(&kOrigin, 0.016f, instant(), always_blocked);
	CHECK(source.applied == 0);
	CHECK(processor.source_count() == 0);
}

TEST_CASE("the observer sees every cast") {
	OcclusionProcessor processor;
	FakeSource source;
	source.mode = ObstructionMode::MultipleRays;
	processor.add_source(&source);

	int direct = 0, indirect = 0;
	processor.set_observer([&](const RayCast &p_ray) {
		CHECK(p_ray.source == &source);
		(p_ray.indirect ? indirect : direct)++;
	});
	processor.update(&kOrigin, 0.016f, instant(), always_blocked);
	CHECK(direct == 1);
	CHECK(indirect == 1);
}

TEST_CASE("no listener releases every source to zero") {
	OcclusionProcessor processor;
	FakeSource source;
	processor.add_source(&source);
	processor.update(&kOrigin, 0.016f, instant(), always_blocked);
	REQUIRE(source.obstruction > 0.0f);

	int casts = 0;
	const CastFn counting = [&](OcclusionSource &, const Vec3 &, const Vec3 &) {
		casts++;
		return 0.8f;
	};
	processor.update(nullptr, 0.016f, instant(), counting);
	CHECK(casts == 0);
	CHECK(processor.last_ray_count() == 0);
	CHECK(source.obstruction == Approx(0.0f));
	CHECK(source.occlusion == Approx(0.0f));
}

TEST_CASE("a negative cast result makes the source ineligible this tick") {
	OcclusionProcessor processor;
	FakeSource source;
	processor.add_source(&source);
	processor.update(&kOrigin, 0.016f, instant(), always_blocked);
	REQUIRE(source.obstruction == Approx(0.8f));

	processor.update(&kOrigin, 0.016f, instant(), [](OcclusionSource &, const Vec3 &, const Vec3 &) { return -1.0f; });
	CHECK(source.obstruction == Approx(0.0f));
	CHECK(processor.last_ray_count() == 0);

	// Castable again: it is picked up on the next tick.
	processor.update(&kOrigin, 0.016f, instant(), always_blocked);
	CHECK(source.obstruction == Approx(0.8f));
}

TEST_CASE("40 sources with budget 4 cast at most 4 rays per update") {
	OcclusionProcessor processor;
	std::vector<FakeSource> sources(40);
	for (size_t i = 0; i < sources.size(); i++) {
		sources[i].location = Vec3(1.0f + static_cast<float>(i) * 0.5f, 0, 0);
		sources[i].mode = (i % 2 == 0) ? ObstructionMode::SingleRay : ObstructionMode::MultipleRays;
		processor.add_source(&sources[i]);
	}
	OcclusionSettings settings = instant();
	settings.ray_budget_per_frame = 4;

	int casts = 0;
	const CastFn counting = [&](OcclusionSource &, const Vec3 &, const Vec3 &) {
		casts++;
		return 0.5f;
	};
	for (int frame = 0; frame < 30; frame++) {
		casts = 0;
		processor.update(&kOrigin, 0.016f, settings, counting);
		CHECK(casts <= 4);
		CHECK(processor.last_ray_count() <= 4);
	}
	for (const FakeSource &s : sources) {
		CHECK(s.applied > 0); // nobody starved
	}
}

TEST_CASE("a cheaper source later in the list can still fit the budget") {
	OcclusionProcessor processor;
	FakeSource multi, single;
	multi.mode = ObstructionMode::MultipleRays;
	multi.location = Vec3(1, 0, 0);
	single.location = Vec3(2, 0, 0);
	processor.add_source(&multi);
	processor.add_source(&single);

	OcclusionSettings settings = instant();
	settings.ray_budget_per_frame = 1;
	processor.update(&kOrigin, 0.016f, settings, always_blocked);
	CHECK(processor.last_ray_count() == 1);
	CHECK(single.applied == 1);
	CHECK(multi.applied == 0);
}

TEST_CASE("indirect rays cycle through distinct offsets") {
	OcclusionProcessor processor;
	FakeSource source;
	source.mode = ObstructionMode::MultipleRays;
	processor.add_source(&source);

	std::vector<Vec3> targets;
	processor.set_observer([&](const RayCast &p_ray) {
		if (p_ray.indirect) {
			targets.push_back(p_ray.to);
		}
	});
	for (int i = 0; i < 4; i++) {
		processor.update(&kOrigin, 0.016f, instant(), always_blocked);
	}
	REQUIRE(targets.size() == 4);
	CHECK(targets[0] != targets[1]);
	CHECK(targets[1] != targets[2]);
}

TEST_CASE("a source at the listener falls back to forward and casts finite rays") {
	OcclusionProcessor processor;
	FakeSource source;
	source.mode = ObstructionMode::MultipleRays;
	source.location = Vec3(0, 0, 0);
	processor.add_source(&source);

	bool finite = true;
	processor.set_observer([&](const RayCast &p_ray) {
		finite = finite && std::isfinite(p_ray.to.x) && std::isfinite(p_ray.to.y) && std::isfinite(p_ray.to.z);
	});
	processor.update(&kOrigin, 0.016f, instant(), always_blocked);
	CHECK(finite);
}

TEST_CASE("an axis parallel to up still builds a valid indirect frame") {
	OcclusionProcessor processor;
	FakeSource source;
	source.mode = ObstructionMode::MultipleRays;
	source.location = Vec3(0, 5, 0);
	processor.add_source(&source);

	OcclusionSettings settings = instant();
	settings.indirect_radius = 1.0f;
	Vec3 indirect_to;
	processor.set_observer([&](const RayCast &p_ray) {
		if (p_ray.indirect) {
			indirect_to = p_ray.to;
		}
	});
	processor.update(&kOrigin, 0.016f, settings, always_blocked);
	CHECK(std::isfinite(indirect_to.x));
	CHECK(indirect_to.y == Approx(0.0f).epsilon(0.0001));
	CHECK(indirect_to.length() <= 1.0001f);
}

TEST_CASE("remove_source from inside apply_occlusion is safe") {
	OcclusionProcessor processor;
	FakeSource a, b, c;
	a.location = Vec3(1, 0, 0);
	b.location = Vec3(2, 0, 0);
	c.location = Vec3(3, 0, 0);
	a.on_apply = [&]() {
		processor.remove_source(&a);
		processor.remove_source(&b);
	};
	processor.add_source(&a);
	processor.add_source(&b);
	processor.add_source(&c);

	processor.update(&kOrigin, 0.016f, instant(), always_blocked);
	CHECK(a.applied == 1);
	CHECK(b.applied == 0); // removed before its write
	CHECK(c.applied == 1);
	CHECK(processor.source_count() == 1);

	processor.update(&kOrigin, 0.016f, instant(), always_blocked);
	CHECK(a.applied == 1);
	CHECK(b.applied == 0);
}

TEST_CASE("remove_source from inside the cast is safe") {
	OcclusionProcessor processor;
	FakeSource a, b;
	a.location = Vec3(1, 0, 0);
	b.location = Vec3(2, 0, 0);
	processor.add_source(&a);
	processor.add_source(&b);

	processor.update(&kOrigin, 0.016f, instant(), [&](OcclusionSource &p_source, const Vec3 &, const Vec3 &) {
		if (&p_source == &a) {
			processor.remove_source(&a);
		}
		return 0.8f;
	});
	CHECK(a.applied == 0);
	CHECK(b.applied == 1);
	CHECK(processor.source_count() == 1);
}

TEST_CASE("changing the indirect ray count resets the stored results") {
	OcclusionProcessor processor;
	FakeSource source;
	source.mode = ObstructionMode::MultipleRays;
	processor.add_source(&source);

	for (int i = 0; i < 8; i++) {
		processor.update(&kOrigin, 0.016f, instant(), direct_blocked_only);
	}
	REQUIRE(source.obstruction == Approx(0.8f));

	// Reset to unknown: the first cast under the new count is the only known result.
	OcclusionSettings settings = instant();
	settings.indirect_ray_count = 6;
	processor.update(&kOrigin, 0.016f, settings, always_blocked);
	CHECK(source.occlusion == Approx(0.8f));
	CHECK(source.obstruction == Approx(0.0f));
}

TEST_CASE("clear drops every source") {
	OcclusionProcessor processor;
	FakeSource source;
	processor.add_source(&source);
	processor.clear();
	CHECK(processor.source_count() == 0);
	processor.update(&kOrigin, 0.016f, instant(), always_blocked);
	CHECK(source.applied == 0);
}

TEST_CASE("replace_source keeps the values and hands the writes to the new source") {
	OcclusionProcessor processor;
	FakeSource old_source, new_source;
	processor.add_source(&old_source);
	processor.update(&kOrigin, 0.016f, instant(), always_blocked);
	REQUIRE(old_source.obstruction > 0.0f);
	const float carried = old_source.obstruction;
	const int old_writes = old_source.applied;

	processor.replace_source(&old_source, &new_source);
	CHECK(processor.source_count() == 1);

	// The new source is ineligible: its value smooths down from the carried one instead of snapping to 0.
	new_source.active = false;
	OcclusionSettings settings = instant();
	settings.release_time = 0.5f;
	processor.update(&kOrigin, 0.1f, settings, always_blocked);
	CHECK(old_source.applied == old_writes);
	CHECK(new_source.applied == 1);
	CHECK(new_source.obstruction > 0.0f);
	CHECK(new_source.obstruction < carried);

	for (int i = 0; i < 100; i++) {
		processor.update(&kOrigin, 0.1f, settings, always_blocked);
	}
	CHECK(new_source.obstruction == Approx(0.0f).epsilon(0.01));
	CHECK(old_source.applied == old_writes);
}

TEST_CASE("replace_source ignores an unknown source and is safe during an update") {
	OcclusionProcessor processor;
	FakeSource a, b, stranger;
	processor.add_source(&a);
	processor.replace_source(&stranger, &b);
	CHECK(processor.source_count() == 1);
	processor.update(&kOrigin, 0.016f, instant(), always_blocked);
	CHECK(a.applied == 1);
	CHECK(b.applied == 0);

	a.on_apply = [&]() { processor.replace_source(&a, &b); };
	a.active = true;
	processor.update(&kOrigin, 0.016f, instant(), [](OcclusionSource &, const Vec3 &, const Vec3 &) { return 0.0f; });
	CHECK(processor.source_count() == 1);
	b.on_apply = nullptr;
	processor.update(&kOrigin, 0.016f, instant(), always_blocked);
	CHECK(b.applied >= 1);
	const int a_writes = a.applied;
	processor.update(&kOrigin, 0.016f, instant(), always_blocked);
	CHECK(a.applied == a_writes);
}
