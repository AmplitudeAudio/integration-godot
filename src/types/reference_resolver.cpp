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

#include "types/reference_resolver.h"

namespace amplitude_godot {

ResolveVia choose_lookup(const RefKey &key) {
	if (key.id != 0) {
		return ResolveVia::Id;
	}
	return key.name.empty() ? ResolveVia::Invalid : ResolveVia::Name;
}

bool should_warn_name_fallback(const RefKey &key) {
	return choose_lookup(key) == ResolveVia::Name;
}

} // namespace amplitude_godot
