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

#include <cstdint>
#include <string>
#include <vector>

#include "editor_model/project_index.h"

using namespace amplitude_godot::editor_model;

namespace {

const char *beep_json = R"({"id":2000000001,"name":"beep","effect":0,"bus":1,"attenuation":0,"path":"beep.wav"})";
const char *switch_json = R"({"id":2000000004,"name":"test_switch","states":[{"id":1,"name":"a"},{"id":2,"name":"b"}]})";
const char *init_bank_json = R"({"id":1,"name":"init","sounds":["beep.amsound"],"switches":["test_switch.amswitch"]})";
const char *buses_json = R"({"buses":[{"id":1,"name":"master","gain":1,"child_buses":[2]},{"id":2,"name":"voices","gain":1}]})";

std::string sound(uint64_t p_id, const char *p_name, const std::string &p_extra = "") {
	return "{\"id\":" + std::to_string(p_id) + ",\"name\":\"" + p_name + "\"" + p_extra + "}";
}

std::string attenuator(uint64_t p_id, const char *p_zone_type, const char *p_inner, const char *p_outer) {
	return "{\"id\":" + std::to_string(p_id) + ",\"name\":\"att" + std::to_string(p_id) + "\",\"shape\":{\"zone_type\":\"" + p_zone_type + "\",\"zone\":{\"inner\":" + p_inner + ",\"outer\":" + p_outer + "}}}";
}

} // namespace

TEST_CASE("project index: counts, names and ignored paths") {
	const ProjectIndex index = ProjectIndex::build({
			{ "sounds/beep.json", beep_json },
			{ "switches/test_switch.json", switch_json },
			{ "soundbanks/init.json", init_bank_json },
			{ "pc.buses.json", buses_json },
			{ "pipelines/default.json", R"({"id":9,"name":"pipe"})" },
			{ "pc.config.json", R"({"id":10,"name":"cfg"})" },
			{ "sounds/x.json.meta", "not json at all" },
	});

	CHECK(index.errors().empty());
	CHECK_FALSE(index.empty());
	REQUIRE(index.objects(ObjectKind::Sound).size() == 1);
	CHECK(index.objects(ObjectKind::Sound)[0].name == "beep");
	CHECK(index.objects(ObjectKind::Sound)[0].id == 2000000001);
	CHECK(index.objects(ObjectKind::Sound)[0].relative_path == "sounds/beep.json");
	CHECK(index.objects(ObjectKind::Switch).size() == 1);
	CHECK(index.objects(ObjectKind::SoundBank).size() == 1);
	CHECK(index.objects(ObjectKind::Event).empty());

	const std::vector<ObjectInfo> &buses = index.objects(ObjectKind::Bus);
	REQUIRE(buses.size() == 2);
	CHECK(buses[0].name == "master");
	CHECK(buses[1].name == "voices");
	CHECK(buses[0].relative_path == "pc.buses.json");

	REQUIRE(index.find(ObjectKind::Sound, 2000000001) != nullptr);
	CHECK(index.find(ObjectKind::Sound, 2000000001)->name == "beep");
	CHECK(index.find(ObjectKind::Event, 2000000001) == nullptr);
}

TEST_CASE("project index: empty input is empty") {
	const ProjectIndex index = ProjectIndex::build({});
	CHECK(index.empty());
	CHECK(index.errors().empty());
	CHECK(index.switch_states(1).empty());
	CHECK_FALSE(index.attenuation_for(1).has_value());
}

TEST_CASE("project index: sorts by name ignoring case, then path") {
	const ProjectIndex index = ProjectIndex::build({
			{ "sounds/b.json", sound(1, "beta") },
			{ "sounds/a.json", sound(2, "Alpha") },
			{ "sounds/z.json", sound(3, "same") },
			{ "sounds/y.json", sound(4, "Same") },
	});
	const std::vector<ObjectInfo> &sounds = index.objects(ObjectKind::Sound);
	REQUIRE(sounds.size() == 4);
	CHECK(sounds[0].name == "Alpha");
	CHECK(sounds[1].name == "beta");
	// "same" and "Same" tie ignoring case: the path decides.
	CHECK(sounds[2].relative_path == "sounds/y.json");
	CHECK(sounds[3].relative_path == "sounds/z.json");
}

TEST_CASE("project index: result does not depend on document order") {
	const std::vector<SourceDocument> forward = {
		{ "sounds/a.json", sound(1, "same") },
		{ "sounds/b.json", sound(2, "same") },
		{ "pc.buses.json", R"({"buses":[{"id":5,"name":"one"}]})" },
		{ "mobile.buses.json", R"({"buses":[{"id":5,"name":"two"}]})" },
	};
	std::vector<SourceDocument> backward(forward.rbegin(), forward.rend());
	const ProjectIndex a = ProjectIndex::build(forward);
	const ProjectIndex b = ProjectIndex::build(backward);
	CHECK(a.objects(ObjectKind::Sound)[0].id == b.objects(ObjectKind::Sound)[0].id);
	// A repeated bus id is listed once, from the first file in path order.
	REQUIRE(a.objects(ObjectKind::Bus).size() == 1);
	CHECK(a.objects(ObjectKind::Bus)[0].relative_path == "mobile.buses.json");
	CHECK(a.objects(ObjectKind::Bus)[0].name == "two");
	CHECK(b.objects(ObjectKind::Bus)[0].relative_path == "mobile.buses.json");
	CHECK(a.errors().empty());
}

TEST_CASE("project index: bank files follow the processed path rule") {
	const ProjectIndex index = ProjectIndex::build({
			{ "soundbanks/init.json", sound(1, "init") },
			{ "soundbanks/a/b.json", sound(2, "nested") },
	});
	REQUIRE(index.find(ObjectKind::SoundBank, 1) != nullptr);
	CHECK(index.find(ObjectKind::SoundBank, 1)->bank_file == "init.ambank");
	REQUIRE(index.find(ObjectKind::SoundBank, 2) != nullptr);
	CHECK(index.find(ObjectKind::SoundBank, 2)->bank_file == "a/b.ambank");
	CHECK(ProjectIndex::build({ { "sounds/s.json", sound(3, "s") } }).find(ObjectKind::Sound, 3)->bank_file.empty());
}

TEST_CASE("project index: switch states keep file order") {
	const ProjectIndex index = ProjectIndex::build({ { "switches/test_switch.json", switch_json } });
	const std::vector<SwitchState> &states = index.switch_states(2000000004);
	REQUIRE(states.size() == 2);
	CHECK(states[0].id == 1);
	CHECK(states[0].name == "a");
	CHECK(states[1].id == 2);
	CHECK(states[1].name == "b");
	CHECK(index.switch_states(99).empty());
}

TEST_CASE("project index: attenuation shapes") {
	const ProjectIndex index = ProjectIndex::build({
			{ "attenuators/sphere.json", attenuator(100, "Sphere", R"({"radius":1})", R"({"radius":10})") },
			{ "attenuators/box.json", attenuator(101, "Box", R"({"half_width":1,"half_height":2,"half_depth":3})", R"({"half_width":4,"half_height":5,"half_depth":6})") },
			{ "attenuators/capsule.json", attenuator(102, "Capsule", R"({"radius":1,"half_height":2})", R"({"radius":3,"half_height":4})") },
			{ "attenuators/cone.json", attenuator(103, "cOnE", R"({"radius":1.5,"height":2})", R"({"radius":3})") },
			{ "attenuators/odd.json", attenuator(104, "Torus", "{}", "{}") },
			{ "sounds/s.json", sound(1, "s", ",\"attenuation\":100") },
			{ "sounds/b.json", sound(2, "b", ",\"attenuation\":101") },
			{ "sounds/c.json", sound(3, "c", ",\"attenuation\":102") },
			{ "sounds/k.json", sound(4, "k", ",\"attenuation\":103") },
			{ "sounds/o.json", sound(5, "o", ",\"attenuation\":104") },
			{ "sounds/n.json", sound(6, "n", ",\"attenuation\":0") },
			{ "sounds/m.json", sound(7, "m", ",\"attenuation\":999") },
	});

	auto sphere = index.attenuation_for(1);
	REQUIRE(sphere.has_value());
	CHECK(sphere->kind == AttenuationKind::Sphere);
	CHECK(sphere->inner == std::vector<float>{ 1.0f });
	CHECK(sphere->outer == std::vector<float>{ 10.0f });

	auto box = index.attenuation_for(2);
	REQUIRE(box.has_value());
	CHECK(box->kind == AttenuationKind::Box);
	CHECK(box->inner == std::vector<float>{ 1.0f, 2.0f, 3.0f });
	CHECK(box->outer == std::vector<float>{ 4.0f, 5.0f, 6.0f });

	auto capsule = index.attenuation_for(3);
	REQUIRE(capsule.has_value());
	CHECK(capsule->kind == AttenuationKind::Capsule);
	CHECK(capsule->inner == std::vector<float>{ 1.0f, 2.0f });
	CHECK(capsule->outer == std::vector<float>{ 3.0f, 4.0f });

	auto cone = index.attenuation_for(4);
	REQUIRE(cone.has_value());
	CHECK(cone->kind == AttenuationKind::Cone);
	CHECK(cone->inner == std::vector<float>{ 1.5f, 2.0f });
	CHECK(cone->outer == std::vector<float>{ 3.0f, 0.0f }); // missing numbers read 0

	CHECK_FALSE(index.attenuation_for(5).has_value()); // unknown zone type
	CHECK_FALSE(index.attenuation_for(6).has_value()); // no link
	CHECK_FALSE(index.attenuation_for(7).has_value()); // dangling link
	CHECK_FALSE(index.attenuation_for(12345).has_value());
}

TEST_CASE("project index: a broken document gives one error and the rest still load") {
	const ProjectIndex index = ProjectIndex::build({
			{ "sounds/bad.json", "{\n\"id\": 1,\n\"name\": }" },
			{ "sounds/beep.json", beep_json },
	});
	REQUIRE(index.errors().size() == 1);
	CHECK(index.errors()[0].find("sounds/bad.json") == 0);
	CHECK(index.errors()[0].find("line") != std::string::npos);
	CHECK(index.objects(ObjectKind::Sound).size() == 1);
}

TEST_CASE("project index: ids keep 64 bits and non-integer ids are skipped") {
	const ProjectIndex index = ProjectIndex::build({
			{ "sounds/max.json", R"({"id":18446744073709551615,"name":"max"})" },
			{ "sounds/frac.json", R"({"id":1.5,"name":"frac"})" },
			{ "sounds/neg.json", R"({"id":-3,"name":"neg"})" },
			{ "sounds/noname.json", R"({"id":8})" },
			{ "sounds/noid.json", R"({"name":"noid"})" },
	});
	CHECK(index.errors().empty());
	REQUIRE(index.objects(ObjectKind::Sound).size() == 1);
	CHECK(index.objects(ObjectKind::Sound)[0].id == UINT64_MAX);
	CHECK(index.find(ObjectKind::Sound, UINT64_MAX) != nullptr);
}

TEST_CASE("project index: a duplicate id across kinds is reported and both stay listed") {
	const ProjectIndex index = ProjectIndex::build({
			{ "sounds/a.json", sound(7, "snd") },
			{ "events/b.json", sound(7, "evt") },
	});
	REQUIRE(index.errors().size() == 1);
	CHECK(index.errors()[0] == "sounds/a.json: duplicate id 7 (also in events/b.json)");
	CHECK(index.objects(ObjectKind::Sound).size() == 1);
	CHECK(index.objects(ObjectKind::Event).size() == 1);
}

TEST_CASE("project index: a bus id may equal an object id") {
	const ProjectIndex index = ProjectIndex::build({
			{ "sounds/a.json", sound(1, "snd") },
			{ "pc.buses.json", R"({"buses":[{"id":1,"name":"master"},{"id":"x","name":"bad"},{"id":3}]})" },
	});
	CHECK(index.errors().empty());
	CHECK(index.objects(ObjectKind::Bus).size() == 1);
	CHECK(index.objects(ObjectKind::Sound).size() == 1);
}

TEST_CASE("index_warning: no errors gives an empty message") {
	CHECK(index_warning({}).empty());
}

TEST_CASE("index_warning: a parse error is printed in full") {
	const std::vector<std::string> errors = { "sounds/bad.json: unexpected token (line 3)" };
	CHECK(index_warning(errors) == "[Amplitude] project index: 1 problem(s): sounds/bad.json: unexpected token (line 3)");
}

TEST_CASE("index_warning: a duplicate id names both files") {
	const ProjectIndex index = ProjectIndex::build({
			{ "sounds/a.json", sound(7, "snd") },
			{ "events/b.json", sound(7, "evt") },
	});
	const std::string message = index_warning(index.errors());
	CHECK(message.find("sounds/a.json") != std::string::npos);
	CHECK(message.find("events/b.json") != std::string::npos);
	CHECK(message.find("1 problem(s)") != std::string::npos);
	CHECK(message.find("failed to parse") == std::string::npos);
}

TEST_CASE("index_warning: several problems are joined with semicolons") {
	const std::vector<std::string> errors = { "a.json: broken (line 1)", "b.json: duplicate id 7 (also in c.json)" };
	CHECK(index_warning(errors) == "[Amplitude] project index: 2 problem(s): a.json: broken (line 1); b.json: duplicate id 7 (also in c.json)");
}

TEST_CASE("project index: extra errors from the loader are appended after the parse errors") {
	const ProjectIndex index = ProjectIndex::build({ { "sounds/a.json", "{" } }, { "deep: folder nesting deeper than 32 levels skipped" });
	REQUIRE(index.errors().size() == 2);
	CHECK(index.errors()[1] == "deep: folder nesting deeper than 32 levels skipped");
}
