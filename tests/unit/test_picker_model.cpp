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
#include <string_view>
#include <vector>

#include "editor_model/picker_model.h"
#include "editor_model/project_index.h"

using namespace amplitude_godot::editor_model;

namespace {

std::string named(uint64_t p_id, const char *p_name) {
	return "{\"id\":" + std::to_string(p_id) + ",\"name\":\"" + p_name + "\"}";
}

ProjectIndex sample_index() {
	return ProjectIndex::build({
			{ "sounds/beep.json", named(1, "beep") },
			{ "sounds/Alpha.json", named(2, "Alpha") },
			{ "collections/mix.json", named(3, "mix") },
			{ "switch_containers/sw.json", named(4, "sw") },
			{ "events/play.json", named(5, "play") },
			{ "effects/lpf.json", named(6, "lpf") },
			{ "rtpc/volume.json", named(7, "volume") },
			{ "switches/surface.json", R"({"id":8,"name":"surface","states":[{"id":1,"name":"grass"},{"id":2,"name":"stone"}]})" },
			{ "pc.buses.json", R"({"buses":[{"id":9,"name":"master"}]})" },
			{ "soundbanks/init.json", named(10, "init") },
	});
}

std::vector<std::string> labels_of(const std::vector<PickerEntry> &p_entries) {
	std::vector<std::string> result;
	for (const PickerEntry &entry : p_entries) {
		result.push_back(entry.label);
	}
	return result;
}

} // namespace

TEST_CASE("picker model: ref kinds come from the ref class names") {
	CHECK(ref_kind_for_class("AmplitudeSoundObjectRef") == RefKind::SoundObject);
	CHECK(ref_kind_for_class("AmplitudeEventRef") == RefKind::Event);
	CHECK(ref_kind_for_class("AmplitudeEffectRef") == RefKind::Effect);
	CHECK(ref_kind_for_class("AmplitudeRtpcRef") == RefKind::Rtpc);
	CHECK(ref_kind_for_class("AmplitudeSwitchRef") == RefKind::Switch);
	CHECK(ref_kind_for_class("AmplitudeBusRef") == RefKind::Bus);
	CHECK(ref_kind_for_class("AmplitudeSoundBankRef") == RefKind::SoundBank);
	CHECK_FALSE(ref_kind_for_class("AmplitudeRef").has_value());
	CHECK_FALSE(ref_kind_for_class("Resource").has_value());
	CHECK_FALSE(ref_kind_for_class("").has_value());
	CHECK_FALSE(ref_kind_for_class("amplitudesoundobjectref").has_value());
}

TEST_CASE("picker model: the empty-index hint is verbatim") {
	CHECK(std::string(kEmptyIndexHint) == "Set amplitude_audio/project/sources_path to browse");
}

TEST_CASE("picker model: sound object entries list sounds, then collections, then switch containers") {
	const ProjectIndex index = sample_index();
	const std::vector<PickerEntry> entries = picker_entries(index, RefKind::SoundObject);

	REQUIRE(entries.size() == 4);
	CHECK(entries[0].label == "Alpha");
	CHECK(entries[1].label == "beep");
	CHECK(entries[2].label == "[Collection] mix");
	CHECK(entries[3].label == "[SwitchContainer] sw");

	CHECK(entries[0].id == 2);
	CHECK(entries[0].name == "Alpha");
	CHECK(entries[0].tooltip == "sounds/Alpha.json");
	CHECK(entries[2].id == 3);
	CHECK(entries[2].name == "mix");
	CHECK(entries[2].tooltip == "collections/mix.json");
	CHECK(entries[3].tooltip == "switch_containers/sw.json");
	CHECK(entries[0].bank_file.empty());
}

TEST_CASE("picker model: other kinds list only their own objects, labelled by name") {
	const ProjectIndex index = sample_index();

	REQUIRE(picker_entries(index, RefKind::Event).size() == 1);
	CHECK(picker_entries(index, RefKind::Event)[0].label == "play");
	CHECK(picker_entries(index, RefKind::Event)[0].tooltip == "events/play.json");
	CHECK(labels_of(picker_entries(index, RefKind::Effect)) == std::vector<std::string>{ "lpf" });
	CHECK(labels_of(picker_entries(index, RefKind::Rtpc)) == std::vector<std::string>{ "volume" });
	CHECK(labels_of(picker_entries(index, RefKind::Switch)) == std::vector<std::string>{ "surface" });
	CHECK(labels_of(picker_entries(index, RefKind::Bus)) == std::vector<std::string>{ "master" });
	CHECK(picker_entries(index, RefKind::Bus)[0].tooltip == "pc.buses.json");
	CHECK(labels_of(picker_entries(index, RefKind::SoundBank)) == std::vector<std::string>{ "init" });
}

TEST_CASE("picker model: sound bank entries carry the built bank file") {
	const ProjectIndex index = sample_index();
	const std::vector<PickerEntry> entries = picker_entries(index, RefKind::SoundBank);

	REQUIRE(entries.size() == 1);
	CHECK(entries[0].id == 10);
	CHECK(entries[0].name == "init");
	CHECK(entries[0].bank_file == "init.ambank");
}

TEST_CASE("picker model: an empty index gives no entries") {
	const ProjectIndex index = ProjectIndex::build({});
	CHECK(picker_entries(index, RefKind::SoundObject).empty());
	CHECK(picker_entries(index, RefKind::SoundBank).empty());
	CHECK(switch_state_entries(index, 8).empty());
}

TEST_CASE("picker model: switch state entries follow file order") {
	const ProjectIndex index = sample_index();
	const std::vector<PickerEntry> states = switch_state_entries(index, 8);

	REQUIRE(states.size() == 2);
	CHECK(states[0].id == 1);
	CHECK(states[0].label == "grass");
	CHECK(states[1].id == 2);
	CHECK(states[1].label == "stone");
	CHECK(switch_state_entries(index, 99).empty());
}

TEST_CASE("picker model: display label for a set id") {
	const ProjectIndex index = sample_index();
	const std::vector<PickerEntry> sounds = picker_entries(index, RefKind::SoundObject);

	CHECK(display_label(sounds, 2) == "Alpha");
	CHECK(display_label(sounds, 3) == "[Collection] mix");
	CHECK(display_label(sounds, 99) == "<missing: 99>");
}

TEST_CASE("picker model: display label for an unset id") {
	const ProjectIndex index = sample_index();
	const std::vector<PickerEntry> sounds = picker_entries(index, RefKind::SoundObject);

	CHECK(display_label(sounds, 0) == "");
	CHECK(display_label(sounds, 0, "") == "");
	CHECK(display_label({}, 0) == "");
}

TEST_CASE("picker model: display label for a sound bank matches on its file when the id is 0") {
	const ProjectIndex index = sample_index();
	const std::vector<PickerEntry> banks = picker_entries(index, RefKind::SoundBank);

	CHECK(display_label(banks, 0, "init.ambank") == "init");
	CHECK(display_label(banks, 0, "gone.ambank") == "<missing: gone.ambank>");
	CHECK(display_label(banks, 10, "init.ambank") == "init");
	CHECK(display_label(banks, 77, "init.ambank") == "<missing: 77>");
}

TEST_CASE("picker model: state display label") {
	const ProjectIndex index = sample_index();

	CHECK(state_display_label(index, 8, 0) == "");
	CHECK(state_display_label(index, 0, 0) == "");
	CHECK(state_display_label(index, 0, 2) == "ID: 2");
	CHECK(state_display_label(index, 8, 2) == "stone");
	CHECK(state_display_label(index, 8, 9) == "<missing: 9>");
}

TEST_CASE("picker model: a state survives a switch change only if the new switch has it") {
	const ProjectIndex index = ProjectIndex::build({
			{ "switches/a.json", R"({"id":8,"name":"a","states":[{"id":1,"name":"x"},{"id":2,"name":"y"}]})" },
			{ "switches/b.json", R"({"id":9,"name":"b","states":[{"id":2,"name":"z"}]})" },
	});

	CHECK(state_after_switch_change(index, 9, 2) == 2);
	CHECK(state_after_switch_change(index, 9, 1) == 0);
	CHECK(state_after_switch_change(index, 99, 1) == 0);
	CHECK(state_after_switch_change(index, 0, 2) == 0);
}

TEST_CASE("picker model: filter keeps every index for an empty filter") {
	const std::vector<PickerEntry> entries = picker_entries(sample_index(), RefKind::SoundObject);
	CHECK(filter_entries(entries, "") == std::vector<size_t>{ 0, 1, 2, 3 });
	CHECK(filter_entries({}, "").empty());
}

TEST_CASE("picker model: filter is an ASCII case-insensitive substring match on the label") {
	const std::vector<PickerEntry> entries = picker_entries(sample_index(), RefKind::SoundObject);

	CHECK(filter_entries(entries, "ALP") == std::vector<size_t>{ 0 });
	CHECK(filter_entries(entries, "collection") == std::vector<size_t>{ 2 });
	CHECK(filter_entries(entries, "E") == std::vector<size_t>{ 1, 2, 3 });
	CHECK(filter_entries(entries, "xyz").empty());
}

TEST_CASE("picker model: filter does not fold non-ASCII letters") {
	const std::vector<PickerEntry> entries = {
		PickerEntry{ 1, "\xC3\x89t\xC3\xA9", "", "", "" }, // "Été"
	};
	CHECK(filter_entries(entries, "t\xC3\xA9") == std::vector<size_t>{ 0 });
	CHECK(filter_entries(entries, "\xC3\xA9t\xC3\xA9").empty());
}
