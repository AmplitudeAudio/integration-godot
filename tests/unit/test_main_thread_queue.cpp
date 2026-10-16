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

#include <atomic>
#include <thread>
#include <vector>

#include "runtime/main_thread_queue.h"

using amplitude_godot::MainThreadQueue;

TEST_CASE("drain runs callbacks in post order") {
	MainThreadQueue queue;
	std::vector<int> order;

	queue.post([&order] { order.push_back(1); });
	queue.post([&order] { order.push_back(2); });
	queue.post([&order] { order.push_back(3); });

	CHECK(queue.drain() == 3);
	CHECK(order == std::vector<int> { 1, 2, 3 });
}

TEST_CASE("posting during drain is deferred to next drain") {
	MainThreadQueue queue;
	int inner_runs = 0;

	queue.post([&queue, &inner_runs] {
		queue.post([&inner_runs] { inner_runs++; });
	});

	CHECK(queue.drain() == 1);
	CHECK(queue.pending() == 1);
	CHECK(inner_runs == 0);

	CHECK(queue.drain() == 1);
	CHECK(queue.pending() == 0);
	CHECK(inner_runs == 1);
}

TEST_CASE("concurrent posts are all drained") {
	MainThreadQueue queue;
	std::atomic<int> executed { 0 };
	constexpr int kThreads = 4;
	constexpr int kPostsPerThread = 1000;

	std::vector<std::thread> threads;
	threads.reserve(kThreads);
	for (int t = 0; t < kThreads; ++t) {
		threads.emplace_back([&queue, &executed] {
			for (int i = 0; i < kPostsPerThread; ++i) {
				queue.post([&executed] { executed.fetch_add(1); });
			}
		});
	}
	for (auto &thread : threads) {
		thread.join();
	}

	CHECK(queue.pending() == kThreads * kPostsPerThread);
	CHECK(queue.drain() == static_cast<size_t>(kThreads * kPostsPerThread));
	CHECK(executed.load() == kThreads * kPostsPerThread);
}

TEST_CASE("drain on empty queue returns 0") {
	MainThreadQueue queue;
	CHECK(queue.drain() == 0);
	CHECK(queue.pending() == 0);
}

TEST_CASE("drain stops when predicate turns false") {
	MainThreadQueue queue;
	bool running = true;
	int second_runs = 0;

	queue.post([&running] { running = false; });
	queue.post([&second_runs] { second_runs++; });

	CHECK(queue.drain([&running] { return running; }) == 1);
	CHECK(second_runs == 0);
	CHECK(queue.pending() == 0);
}

TEST_CASE("clear drops pending callbacks") {
	MainThreadQueue queue;
	int runs = 0;
	queue.post([&runs] { runs++; });
	queue.post([&runs] { runs++; });

	queue.clear();

	CHECK(queue.pending() == 0);
	CHECK(queue.drain() == 0);
	CHECK(runs == 0);
}
