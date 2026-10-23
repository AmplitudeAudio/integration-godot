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

#pragma once

#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace amplitude_godot::editor_model {

enum class ObjectKind { Sound, Collection, SwitchContainer, Event, Rtpc, Switch, SoundBank, Effect, Attenuator, Bus };

struct ObjectInfo {
	ObjectKind kind = ObjectKind::Sound;
	uint64_t id = 0;
	std::string name;
	std::string relative_path;
	std::string bank_file; // SoundBank only: the path of the built .ambank, relative to the build folder
};

struct SwitchState {
	uint64_t id = 0;
	std::string name;
};

enum class AttenuationKind { Sphere = 0, Box = 1, Capsule = 2, Cone = 3 };

struct AttenuationShape {
	AttenuationKind kind = AttenuationKind::Sphere;
	std::vector<float> inner;
	std::vector<float> outer;
};

/// One source file. relative_path is '/'-separated and relative to the sources folder.
struct SourceDocument {
	std::string relative_path;
	std::string text;
};

/// A read-only index of the objects in an Amplitude project's source files.
class ProjectIndex {
public:
	/// p_extra_errors (for example folders the loader skipped) are appended to the errors after the parse problems.
	static ProjectIndex build(const std::vector<SourceDocument> &p_documents, const std::vector<std::string> &p_extra_errors = {});

	const std::vector<ObjectInfo> &objects(ObjectKind p_kind) const;
	const ObjectInfo *find(ObjectKind p_kind, uint64_t p_id) const;
	/// The states of a switch, in file order; empty if the switch is unknown.
	const std::vector<SwitchState> &switch_states(uint64_t p_switch_id) const;
	std::optional<AttenuationShape> attenuation_for(uint64_t p_sound_object_id) const;
	/// Each entry is "relative/path: message".
	const std::vector<std::string> &errors() const { return errors_; }
	/// True when no object of any kind was found.
	bool empty() const;

private:
	static constexpr size_t kind_count = 10;

	std::vector<ObjectInfo> objects_[kind_count];
	std::map<uint64_t, std::vector<SwitchState>> switch_states_;
	std::map<uint64_t, uint64_t> attenuation_links_; // object id -> attenuator id
	std::map<uint64_t, AttenuationShape> shapes_; // attenuator id -> shape
	std::vector<std::string> errors_;
};

/// The warning shown when the index has problems: "[Amplitude] project index: N problem(s): e1; e2". Empty for no errors.
std::string index_warning(const std::vector<std::string> &p_errors);

} // namespace amplitude_godot::editor_model
