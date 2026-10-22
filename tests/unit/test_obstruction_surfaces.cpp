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

#include "spatial/obstruction_surfaces.h"

#include <utility>
#include <vector>
#include <map>
#include <string>

using namespace amplitude_godot::spatial;
using doctest::Approx;

namespace {
ObstructionSurfaces make_surfaces() {
	ObstructionSurfaces surfaces;
	surfaces.build(0.9f, {}, { { "surface", 0.5f }, { "surface.wood", 0.3f } });
	return surfaces;
}

SurfaceFacts facts_with_groups(std::vector<std::string> p_groups) {
	SurfaceFacts facts;
	facts.groups = std::move(p_groups);
	return facts;
}
} // namespace

TEST_CASE("an unknown surface gets the default amount") {
	const ObstructionSurfaces surfaces = make_surfaces();

	CHECK(surfaces.resolve(SurfaceFacts{}) == Approx(0.9f));
	CHECK(surfaces.resolve(facts_with_groups({ "unrelated" })) == Approx(0.9f));
}

TEST_CASE("a group is matched exactly, then up its hierarchy") {
	const ObstructionSurfaces surfaces = make_surfaces();

	CHECK(surfaces.resolve(facts_with_groups({ "surface.wood" })) == Approx(0.3f));
	CHECK(surfaces.resolve(facts_with_groups({ "surface.wood.thin" })) == Approx(0.3f));
	CHECK(surfaces.resolve(facts_with_groups({ "surface.metal.heavy" })) == Approx(0.5f));
	CHECK(surfaces.resolve(facts_with_groups({ "unrelated" })) == Approx(0.9f));
}

TEST_CASE("several matching groups take the highest amount") {
	const ObstructionSurfaces surfaces = make_surfaces();

	CHECK(surfaces.resolve(facts_with_groups({ "surface.wood.thin", "surface.metal" })) == Approx(0.5f));
	CHECK(surfaces.resolve(facts_with_groups({ "surface.metal", "surface.wood" })) == Approx(0.5f));
}

TEST_CASE("an exact material path beats groups") {
	ObstructionSurfaces surfaces;
	surfaces.build(0.9f, { { "res://materials/glass.tres", 0.2f } }, { { "surface", 0.5f } });

	SurfaceFacts facts = facts_with_groups({ "surface" });
	facts.material_path = "res://materials/glass.tres";
	CHECK(surfaces.resolve(facts) == Approx(0.2f));

	facts.material_path = "res://materials/other.tres";
	CHECK(surfaces.resolve(facts) == Approx(0.5f));
}

TEST_CASE("a script override beats everything") {
	ObstructionSurfaces surfaces;
	surfaces.build(0.9f, { { "res://materials/glass.tres", 0.2f } }, { { "surface", 0.5f } });

	SurfaceFacts facts = facts_with_groups({ "surface" });
	facts.material_path = "res://materials/glass.tres";
	facts.override_amount = 0.05f;
	CHECK(surfaces.resolve(facts) == Approx(0.05f));
}

TEST_CASE("amounts are clamped to the unit range") {
	ObstructionSurfaces surfaces;
	surfaces.build(4.0f, {}, {});
	CHECK(surfaces.resolve(SurfaceFacts{}) == Approx(1.0f));

	SurfaceFacts facts;
	facts.override_amount = -2.0f;
	CHECK(surfaces.resolve(facts) == Approx(0.0f));
}

TEST_CASE("building again replaces the previous table") {
	ObstructionSurfaces surfaces = make_surfaces();
	surfaces.build(0.7f, {}, {});
	CHECK(surfaces.resolve(facts_with_groups({ "surface.wood" })) == Approx(0.7f));
}
