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

#include "editor_model/project_index.h"

#include <algorithm>
#include <cctype>
#include <initializer_list>
#include <string_view>

#include "editor_model/json.h"

namespace amplitude_godot::editor_model {

namespace {

struct FolderKind {
	std::string_view folder;
	ObjectKind kind;
};

constexpr FolderKind folder_kinds[] = {
	{ "sounds", ObjectKind::Sound },
	{ "collections", ObjectKind::Collection },
	{ "switch_containers", ObjectKind::SwitchContainer },
	{ "events", ObjectKind::Event },
	{ "rtpc", ObjectKind::Rtpc },
	{ "switches", ObjectKind::Switch },
	{ "soundbanks", ObjectKind::SoundBank },
	{ "effects", ObjectKind::Effect },
	{ "attenuators", ObjectKind::Attenuator },
};

bool ends_with(std::string_view p_text, std::string_view p_suffix) {
	return p_text.size() >= p_suffix.size() && p_text.substr(p_text.size() - p_suffix.size()) == p_suffix;
}

char lower(char p_c) {
	return static_cast<char>(std::tolower(static_cast<unsigned char>(p_c)));
}

bool equals_ignore_case(const std::string &p_a, std::string_view p_b) {
	return p_a.size() == p_b.size() && std::equal(p_a.begin(), p_a.end(), p_b.begin(), [](char a, char b) { return lower(a) == lower(b); });
}

/// -1, 0 or 1, comparing ASCII case-insensitively.
int compare_ignore_case(const std::string &p_a, const std::string &p_b) {
	const size_t n = std::min(p_a.size(), p_b.size());
	for (size_t i = 0; i < n; ++i) {
		const char a = lower(p_a[i]);
		const char b = lower(p_b[i]);
		if (a != b) {
			return static_cast<unsigned char>(a) < static_cast<unsigned char>(b) ? -1 : 1;
		}
	}
	if (p_a.size() == p_b.size()) {
		return 0;
	}
	return p_a.size() < p_b.size() ? -1 : 1;
}

/// The kind a path belongs to; false when the path is ignored.
bool classify(const std::string &p_path, ObjectKind &r_kind) {
	if (!ends_with(p_path, ".json")) {
		return false;
	}
	const size_t slash = p_path.find('/');
	if (slash == std::string::npos) {
		if (ends_with(p_path, ".buses.json")) {
			r_kind = ObjectKind::Bus;
			return true;
		}
		return false;
	}
	const std::string_view folder(p_path.data(), slash);
	for (const FolderKind &entry : folder_kinds) {
		if (entry.folder == folder) {
			r_kind = entry.kind;
			return true;
		}
	}
	return false;
}

std::string bank_file_for(const std::string &p_path) {
	constexpr std::string_view prefix = "soundbanks/";
	std::string result = p_path.substr(prefix.size());
	result.replace(result.size() - 5, 5, ".ambank"); // ".json"
	return result;
}

float number_member(const Json *p_object, const char *p_key) {
	if (p_object == nullptr) {
		return 0.0f;
	}
	const Json *value = p_object->find(p_key);
	if (value == nullptr) {
		return 0.0f;
	}
	if (value->type() != Json::Type::Integer && value->type() != Json::Type::Number) {
		return 0.0f;
	}
	return static_cast<float>(value->as_number());
}

std::vector<float> read_values(const Json *p_zone_part, std::initializer_list<const char *> p_keys) {
	std::vector<float> values;
	for (const char *key : p_keys) {
		values.push_back(number_member(p_zone_part, key));
	}
	return values;
}

std::optional<AttenuationShape> parse_shape(const Json &p_root) {
	const Json *shape = p_root.find("shape");
	if (shape == nullptr || shape->type() != Json::Type::Object) {
		return std::nullopt;
	}
	const Json *zone_type = shape->find("zone_type");
	if (zone_type == nullptr || zone_type->type() != Json::Type::String) {
		return std::nullopt;
	}
	const Json *zone = shape->find("zone");
	const Json *inner = zone != nullptr ? zone->find("inner") : nullptr;
	const Json *outer = zone != nullptr ? zone->find("outer") : nullptr;

	const std::string &type = zone_type->as_string();
	AttenuationShape result;
	if (equals_ignore_case(type, "Sphere")) {
		result.kind = AttenuationKind::Sphere;
		result.inner = read_values(inner, { "radius" });
		result.outer = read_values(outer, { "radius" });
	} else if (equals_ignore_case(type, "Box")) {
		result.kind = AttenuationKind::Box;
		result.inner = read_values(inner, { "half_width", "half_height", "half_depth" });
		result.outer = read_values(outer, { "half_width", "half_height", "half_depth" });
	} else if (equals_ignore_case(type, "Capsule")) {
		result.kind = AttenuationKind::Capsule;
		result.inner = read_values(inner, { "radius", "half_height" });
		result.outer = read_values(outer, { "radius", "half_height" });
	} else if (equals_ignore_case(type, "Cone")) {
		result.kind = AttenuationKind::Cone;
		result.inner = read_values(inner, { "radius", "height" });
		result.outer = read_values(outer, { "radius", "height" });
	} else {
		return std::nullopt;
	}
	return result;
}

} // namespace

ProjectIndex ProjectIndex::build(const std::vector<SourceDocument> &p_documents, const std::vector<std::string> &p_extra_errors) {
	ProjectIndex index;

	std::vector<const SourceDocument *> ordered;
	ordered.reserve(p_documents.size());
	for (const SourceDocument &document : p_documents) {
		ordered.push_back(&document);
	}
	std::stable_sort(ordered.begin(), ordered.end(), [](const SourceDocument *a, const SourceDocument *b) {
		return a->relative_path < b->relative_path;
	});

	std::map<uint64_t, std::string> first_path_by_id; // non-bus ids

	for (const SourceDocument *document : ordered) {
		const std::string &path = document->relative_path;
		ObjectKind kind;
		if (!classify(path, kind)) {
			continue;
		}

		const JsonParseResult parsed = parse_json(document->text);
		if (!parsed.value.has_value()) {
			index.errors_.push_back(path + ": " + parsed.error + " (line " + std::to_string(parsed.line) + ")");
			continue;
		}
		const Json &root = *parsed.value;

		if (kind == ObjectKind::Bus) {
			const Json *buses = root.find("buses");
			if (buses == nullptr) {
				continue;
			}
			for (const Json &bus : buses->as_array()) {
				const Json *id = bus.find("id");
				const Json *name = bus.find("name");
				if (id == nullptr || name == nullptr || !id->as_id().has_value() || name->type() != Json::Type::String) {
					continue;
				}
				const uint64_t bus_id = *id->as_id();
				std::vector<ObjectInfo> &list = index.objects_[static_cast<size_t>(ObjectKind::Bus)];
				const bool seen = std::any_of(list.begin(), list.end(), [bus_id](const ObjectInfo &o) { return o.id == bus_id; });
				if (seen) {
					continue;
				}
				list.push_back({ ObjectKind::Bus, bus_id, name->as_string(), path, std::string() });
			}
			continue;
		}

		const Json *id_value = root.find("id");
		const Json *name_value = root.find("name");
		if (id_value == nullptr || name_value == nullptr || !id_value->as_id().has_value() || name_value->type() != Json::Type::String) {
			continue;
		}
		const uint64_t id = *id_value->as_id();

		const auto first = first_path_by_id.find(id);
		if (first != first_path_by_id.end()) {
			index.errors_.push_back(path + ": duplicate id " + std::to_string(id) + " (also in " + first->second + ")");
		} else {
			first_path_by_id.emplace(id, path);
		}

		ObjectInfo info;
		info.kind = kind;
		info.id = id;
		info.name = name_value->as_string();
		info.relative_path = path;
		if (kind == ObjectKind::SoundBank) {
			info.bank_file = bank_file_for(path);
		}
		index.objects_[static_cast<size_t>(kind)].push_back(std::move(info));

		const Json *attenuation = root.find("attenuation");
		if (attenuation != nullptr) {
			const std::optional<uint64_t> link = attenuation->as_id();
			if (link.has_value() && *link != 0) {
				index.attenuation_links_[id] = *link;
			}
		}

		if (kind == ObjectKind::Switch) {
			std::vector<SwitchState> states;
			const Json *list = root.find("states");
			if (list != nullptr) {
				for (const Json &state : list->as_array()) {
					const Json *state_id = state.find("id");
					const Json *state_name = state.find("name");
					if (state_id == nullptr || state_name == nullptr || !state_id->as_id().has_value() || state_name->type() != Json::Type::String) {
						continue;
					}
					states.push_back({ *state_id->as_id(), state_name->as_string() });
				}
			}
			index.switch_states_[id] = std::move(states);
		} else if (kind == ObjectKind::Attenuator) {
			std::optional<AttenuationShape> shape = parse_shape(root);
			if (shape.has_value()) {
				index.shapes_[id] = std::move(*shape);
			}
		}
	}

	for (std::vector<ObjectInfo> &list : index.objects_) {
		std::stable_sort(list.begin(), list.end(), [](const ObjectInfo &a, const ObjectInfo &b) {
			const int by_name = compare_ignore_case(a.name, b.name);
			if (by_name != 0) {
				return by_name < 0;
			}
			return a.relative_path < b.relative_path;
		});
	}
	index.errors_.insert(index.errors_.end(), p_extra_errors.begin(), p_extra_errors.end());
	return index;
}

const std::vector<ObjectInfo> &ProjectIndex::objects(ObjectKind p_kind) const {
	return objects_[static_cast<size_t>(p_kind)];
}

const ObjectInfo *ProjectIndex::find(ObjectKind p_kind, uint64_t p_id) const {
	for (const ObjectInfo &info : objects(p_kind)) {
		if (info.id == p_id) {
			return &info;
		}
	}
	return nullptr;
}

const std::vector<SwitchState> &ProjectIndex::switch_states(uint64_t p_switch_id) const {
	static const std::vector<SwitchState> none;
	const auto it = switch_states_.find(p_switch_id);
	return it == switch_states_.end() ? none : it->second;
}

std::optional<AttenuationShape> ProjectIndex::attenuation_for(uint64_t p_sound_object_id) const {
	const auto link = attenuation_links_.find(p_sound_object_id);
	if (link == attenuation_links_.end()) {
		return std::nullopt;
	}
	const auto shape = shapes_.find(link->second);
	if (shape == shapes_.end()) {
		return std::nullopt;
	}
	return shape->second;
}

bool ProjectIndex::empty() const {
	return std::all_of(std::begin(objects_), std::end(objects_), [](const std::vector<ObjectInfo> &list) { return list.empty(); });
}

std::string index_warning(const std::vector<std::string> &p_errors) {
	if (p_errors.empty()) {
		return std::string();
	}
	std::string message = "[Amplitude] project index: " + std::to_string(p_errors.size()) + " problem(s): ";
	for (size_t i = 0; i < p_errors.size(); ++i) {
		message += (i == 0 ? "" : "; ") + p_errors[i];
	}
	return message;
}

} // namespace amplitude_godot::editor_model
