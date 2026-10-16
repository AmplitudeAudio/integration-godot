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

#include "scene/pending_triggers.h"

using amplitude_godot::PendingTriggers;

TEST_CASE("take_all") {
	PendingTriggers<int> pending;
	pending.enqueue(3);
	pending.enqueue(1);
	pending.enqueue(2);
	CHECK(pending.size() == 3);
	CHECK(pending.take_all() == std::vector<int>{ 3, 1, 2 });
}

TEST_CASE("cancel removes") {
	PendingTriggers<int> pending;
	pending.enqueue(1);
	pending.enqueue(2);
	pending.enqueue(3);
	pending.cancel(2);
	CHECK_FALSE(pending.contains(2));
	CHECK(pending.contains(1));
	pending.cancel(42); // not queued: no effect
	CHECK(pending.size() == 2);
	CHECK(pending.take_all() == std::vector<int>{ 1, 3 });
}

TEST_CASE("take_all empties") {
	PendingTriggers<int> pending;
	pending.enqueue(1);
	CHECK(pending.take_all().size() == 1);
	CHECK(pending.size() == 0);
	CHECK(pending.take_all().empty());
}
