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

#include "types/reference_resolver.h"

using amplitude_godot::choose_lookup;
using amplitude_godot::RefKey;
using amplitude_godot::ResolveVia;
using amplitude_godot::should_warn_name_fallback;

TEST_CASE("id wins over name") {
	const RefKey key{ 5, "x" };
	CHECK(choose_lookup(key) == ResolveVia::Id);
	CHECK_FALSE(should_warn_name_fallback(key));
}

TEST_CASE("name used when id is 0") {
	const RefKey key{ 0, "x" };
	CHECK(choose_lookup(key) == ResolveVia::Name);
	CHECK(should_warn_name_fallback(key));
}

TEST_CASE("empty key is invalid") {
	const RefKey key{};
	CHECK(choose_lookup(key) == ResolveVia::Invalid);
	CHECK_FALSE(should_warn_name_fallback(key));
}
