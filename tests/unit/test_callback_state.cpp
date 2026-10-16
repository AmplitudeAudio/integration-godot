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

#include <memory>
#include <thread>

#include "runtime/main_thread_queue.h"
#include "types/callback_state.h"

using amplitude_godot::CallbackRegistry;
using amplitude_godot::CallbackState;
using amplitude_godot::MainThreadQueue;

TEST_CASE("deliver calls sink when attached") {
	CallbackState state;
	int last = -1;
	state.attach([&last](int code) { last = code; });
	CHECK(state.attached());
	state.deliver(4);
	CHECK(last == 4);
}

TEST_CASE("deliver after detach is dropped") {
	CallbackState state;
	int calls = 0;
	state.attach([&calls](int) { ++calls; });
	state.detach();
	state.deliver(1);
	CHECK_FALSE(state.attached());
	CHECK(calls == 0);
}

TEST_CASE("a sink may detach its own state") {
	CallbackState state;
	int calls = 0;
	state.attach([&](int) {
		++calls;
		state.detach();
	});
	state.deliver(1);
	state.deliver(1);
	CHECK(calls == 1);
}

TEST_CASE("registry never yields a destroyed state") {
	CallbackRegistry registry;
	uint64_t token = 0;
	{
		auto state = std::make_shared<CallbackState>(7);
		token = registry.add(state);
		CHECK(registry.find(token).lock() == state);
		CHECK(registry.find(token).lock()->session() == 7);
	}
	CHECK(registry.find(token).lock() == nullptr);
	CHECK(registry.find(token + 100).lock() == nullptr);
	registry.remove(token);
	CHECK(registry.size() == 0);
}

TEST_CASE("concurrent attach/detach/deliver from posted tasks is safe") {
	constexpr int kPosts = 2000;
	MainThreadQueue queue;
	CallbackRegistry registry;
	auto state = std::make_shared<CallbackState>();
	const uint64_t token = registry.add(state);
	int delivered = 0;
	state->attach([&delivered](int) { ++delivered; });

	std::thread producer([&] {
		for (int i = 0; i < kPosts; ++i) {
			const std::weak_ptr<CallbackState> weak = registry.find(token);
			queue.post([weak] {
				if (const auto locked = weak.lock()) {
					locked->deliver(1);
				}
			});
		}
	});

	// The main thread detaches while the producer is still posting.
	state->detach();
	producer.join();
	queue.drain();
	CHECK(delivered <= kPosts);
	CHECK(delivered == 0);

	state->attach([&delivered](int) { ++delivered; });
	queue.post([state] { state->deliver(1); });
	queue.drain();
	CHECK(delivered == 1);
}
