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

#include "editor_model/debouncer.h"

using namespace amplitude_godot::editor_model;

TEST_CASE("Debouncer fires once after the delay") {
	Debouncer debouncer(0.3);
	CHECK_FALSE(debouncer.pending());
	CHECK_FALSE(debouncer.consume_if_due(10.0));

	debouncer.poke(0.0);
	CHECK(debouncer.pending());
	CHECK_FALSE(debouncer.consume_if_due(0.29));
	CHECK(debouncer.consume_if_due(0.3));
	CHECK_FALSE(debouncer.consume_if_due(0.4));
	CHECK_FALSE(debouncer.pending());
}

TEST_CASE("Debouncer moves the deadline on each poke") {
	Debouncer debouncer(0.3);
	debouncer.poke(0.0);
	debouncer.poke(0.2);
	CHECK_FALSE(debouncer.consume_if_due(0.3));
	CHECK_FALSE(debouncer.consume_if_due(0.49));
	CHECK(debouncer.consume_if_due(0.5));
}
