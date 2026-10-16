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
#include <string>

namespace amplitude_godot {

/// Identity of an Amplitude asset: a stable id and its name.
struct RefKey {
	uint64_t id = 0;
	std::string name;
};

enum class ResolveVia { Id, Name, Invalid };

/// Id if id != 0; Name if id == 0 and the name is not empty; otherwise Invalid.
ResolveVia choose_lookup(const RefKey &key);

/// True when the key can only be resolved by name (the id is missing), which deserves one warning.
bool should_warn_name_fallback(const RefKey &key);

} // namespace amplitude_godot
