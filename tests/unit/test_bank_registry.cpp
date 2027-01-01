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

#include <algorithm>
#include <string>
#include <vector>

#include "runtime/bank_registry.h"

using amplitude_godot::BankCallbacks;
using amplitude_godot::BankRegistry;

namespace {
struct Fake {
	int load_calls = 0;
	int start_calls = 0;
	int finalize_calls = 0;
	bool finalize_result = false;
	bool load_succeeds = true;
	std::vector<uint64_t> unloaded;
	uint64_t next_id = 1;

	BankCallbacks callbacks() {
		BankCallbacks cb;
		cb.load = [this](const std::string &) -> std::optional<uint64_t> {
			++load_calls;
			if (!load_succeeds) {
				return std::nullopt;
			}
			return next_id++;
		};
		cb.unload = [this](uint64_t id) { unloaded.push_back(id); };
		cb.start_load_sound_files = [this] { ++start_calls; };
		cb.try_finalize_load_sound_files = [this] {
			++finalize_calls;
			return finalize_result;
		};
		return cb;
	}
};
} // namespace

TEST_CASE("first load calls sdk load and start_load_sound_files once") {
	Fake fake;
	BankRegistry reg(fake.callbacks());

	CHECK(reg.load("a.ambank"));
	CHECK(fake.load_calls == 1);
	CHECK(fake.start_calls == 1);
	CHECK(reg.has_pending());
	CHECK_FALSE(reg.is_loaded("a.ambank"));
}

TEST_CASE("second load only bumps ref_count") {
	Fake fake;
	BankRegistry reg(fake.callbacks());

	reg.load("a.ambank");
	reg.load("a.ambank");

	CHECK(reg.ref_count("a.ambank") == 2);
	CHECK(fake.load_calls == 1);
}

TEST_CASE("unload decrements; sdk unload only at zero") {
	Fake fake;
	BankRegistry reg(fake.callbacks());
	reg.load("a.ambank");
	reg.load("a.ambank");
	fake.finalize_result = true;
	reg.update(); // no batch in flight any more, so the unload below is immediate

	reg.unload("a.ambank");
	CHECK(reg.ref_count("a.ambank") == 1);
	CHECK(fake.unloaded.empty());

	reg.unload("a.ambank");
	CHECK(reg.ref_count("a.ambank") == 0);
	REQUIRE(fake.unloaded.size() == 1);
	CHECK(fake.unloaded[0] == 1);
}

TEST_CASE("unload unknown bank is a no-op") {
	Fake fake;
	BankRegistry reg(fake.callbacks());

	reg.unload("missing.ambank");

	CHECK(fake.unloaded.empty());
	CHECK(reg.ref_count("missing.ambank") == 0);
}

TEST_CASE("failed sdk load returns false and leaves no entry") {
	Fake fake;
	fake.load_succeeds = false;
	BankRegistry reg(fake.callbacks());

	CHECK_FALSE(reg.load("a.ambank"));
	int fired = 0;
	CHECK_FALSE(reg.load("a.ambank", [&fired](const std::string &) { ++fired; }));
	CHECK(reg.ref_count("a.ambank") == 0);
	CHECK(fake.start_calls == 0);
	CHECK_FALSE(reg.has_pending());
	CHECK(fired == 0);
}

TEST_CASE("update moves Pending to Loaded only when finalize returns true") {
	Fake fake;
	BankRegistry reg(fake.callbacks());
	std::vector<std::string> loaded;
	reg.load("a.ambank", [&loaded](const std::string &f) { loaded.push_back(f); });

	fake.finalize_result = false;
	reg.update();
	CHECK_FALSE(reg.is_loaded("a.ambank"));
	CHECK(loaded.empty());

	fake.finalize_result = true;
	reg.update();
	CHECK(reg.is_loaded("a.ambank"));
	CHECK_FALSE(reg.has_pending());
	REQUIRE(loaded.size() == 1);
	CHECK(loaded[0] == "a.ambank");

	reg.update();
	CHECK(loaded.size() == 1);
	CHECK(fake.finalize_calls == 2);
}

TEST_CASE("update does not finalize when nothing is pending") {
	Fake fake;
	BankRegistry reg(fake.callbacks());

	reg.update();

	CHECK(fake.finalize_calls == 0);
}

TEST_CASE("loading a Pending bank queues another waiter") {
	Fake fake;
	BankRegistry reg(fake.callbacks());
	int fired = 0;
	reg.load("a.ambank", [&fired](const std::string &) { ++fired; });
	reg.load("a.ambank", [&fired](const std::string &) { ++fired; });

	CHECK(fake.start_calls == 1);
	fake.finalize_result = true;
	reg.update();

	CHECK(fired == 2);
}

TEST_CASE("unload_all unloads every bank once regardless of ref_count") {
	Fake fake;
	BankRegistry reg(fake.callbacks());
	int fired = 0;
	reg.load("a.ambank", [&fired](const std::string &) { ++fired; });
	reg.load("a.ambank");
	reg.load("b.ambank");
	fake.finalize_result = true;
	reg.update(); // a Loaded, b sent in a second batch
	reg.update(); // b Loaded

	reg.unload_all();

	REQUIRE(fake.unloaded.size() == 2);
	std::vector<uint64_t> ids = fake.unloaded;
	std::sort(ids.begin(), ids.end());
	CHECK(ids == std::vector<uint64_t>{ 1, 2 });
	CHECK(reg.ref_count("a.ambank") == 0);
	CHECK(reg.ref_count("b.ambank") == 0);
	CHECK_FALSE(reg.has_pending());
	CHECK(fired == 1); // only the loaded one fired, from the updates above
}

TEST_CASE("loading a bank already Loaded fires on_loaded immediately") {
	Fake fake;
	BankRegistry reg(fake.callbacks());
	reg.load("a.ambank");
	fake.finalize_result = true;
	reg.update();

	int fired = 0;
	CHECK(reg.load("a.ambank", [&fired](const std::string &) { ++fired; }));

	CHECK(fired == 1);
	CHECK(reg.ref_count("a.ambank") == 2);
	CHECK(fake.start_calls == 1);
}

TEST_CASE("unloading a Pending bank defers the sdk unload to the batch finalize and never fires its waiter") {
	Fake fake;
	BankRegistry reg(fake.callbacks());
	int fired = 0;
	reg.load("a.ambank", [&fired](const std::string &) { ++fired; });

	reg.unload("a.ambank");

	CHECK(fake.unloaded.empty());
	CHECK(reg.ref_count("a.ambank") == 0);
	CHECK_FALSE(reg.is_loaded("a.ambank"));
	CHECK_FALSE(reg.has_pending());

	fake.finalize_result = true;
	reg.update();

	REQUIRE(fake.unloaded.size() == 1);
	CHECK(fake.unloaded[0] == 1);
	CHECK(fired == 0);
	CHECK_FALSE(reg.is_batch_in_flight());

	reg.update();
	CHECK(fake.unloaded.size() == 1);
}

TEST_CASE("empty callbacks: load fails without a load callback, unload to zero is safe without an unload callback") {
	BankRegistry no_load(BankCallbacks{});
	CHECK_FALSE(no_load.load("a.ambank"));
	CHECK(no_load.ref_count("a.ambank") == 0);

	BankCallbacks cb;
	cb.load = [](const std::string &) -> std::optional<uint64_t> { return 7; };
	BankRegistry no_unload(cb);
	REQUIRE(no_unload.load("a.ambank"));
	no_unload.unload("a.ambank");
	CHECK(no_unload.ref_count("a.ambank") == 0);
	CHECK_FALSE(no_unload.has_pending());
}

TEST_CASE("a waiter may unload its own bank during update") {
	Fake fake;
	BankRegistry reg(fake.callbacks());
	int fired = 0;
	reg.load("a.ambank", [&reg, &fired](const std::string &file) {
		++fired;
		reg.unload(file);
	});
	fake.finalize_result = true;

	reg.update();

	CHECK(fired == 1);
	CHECK(reg.ref_count("a.ambank") == 0);
	CHECK_FALSE(reg.is_loaded("a.ambank"));
	CHECK_FALSE(reg.has_pending());
	REQUIRE(fake.unloaded.size() == 1);
	CHECK(fake.unloaded[0] == 1);
}

TEST_CASE("a waiter may load another bank during update") {
	Fake fake;
	BankRegistry reg(fake.callbacks());
	int a_fired = 0;
	int b_fired = 0;
	reg.load("a.ambank", [&reg, &a_fired, &b_fired](const std::string &) {
		++a_fired;
		reg.load("b.ambank", [&b_fired](const std::string &) { ++b_fired; });
	});
	fake.finalize_result = true;

	reg.update();

	CHECK(a_fired == 1);
	CHECK(b_fired == 0);
	CHECK(reg.is_loaded("a.ambank"));
	CHECK_FALSE(reg.is_loaded("b.ambank"));
	CHECK(reg.has_pending());
	CHECK(reg.ref_count("b.ambank") == 1);
	CHECK(fake.load_calls == 2);
	CHECK(fake.start_calls == 2);

	reg.update();

	CHECK(b_fired == 1);
	CHECK(reg.is_loaded("b.ambank"));
	CHECK_FALSE(reg.has_pending());
}

TEST_CASE("load during in-flight batch is queued, not sent to sdk") {
	Fake fake;
	BankRegistry reg(fake.callbacks());
	int b_fired = 0;
	reg.load("a.ambank");
	REQUIRE(fake.start_calls == 1);

	CHECK(reg.load("b.ambank", [&b_fired](const std::string &) { ++b_fired; }));
	CHECK(fake.load_calls == 1);
	CHECK(reg.ref_count("b.ambank") == 1);
	CHECK(reg.has_pending());

	fake.finalize_result = true;
	reg.update();
	CHECK(fake.load_calls == 2);
	CHECK(fake.start_calls == 2);
	CHECK(reg.is_loaded("a.ambank"));
	CHECK_FALSE(reg.is_loaded("b.ambank"));
	CHECK(reg.is_batch_in_flight());

	reg.update();
	CHECK(reg.is_loaded("b.ambank"));
	CHECK(b_fired == 1);
	CHECK(fake.start_calls == 2);
	CHECK_FALSE(reg.is_batch_in_flight());
}

TEST_CASE("a queued bank whose sdk load fails is dropped without firing its waiter") {
	Fake fake;
	BankRegistry reg(fake.callbacks());
	int fired = 0;
	reg.load("a.ambank");
	reg.load("b.ambank", [&fired](const std::string &) { ++fired; });
	fake.load_succeeds = false;
	fake.finalize_result = true;

	reg.update();

	CHECK(reg.ref_count("b.ambank") == 0);
	CHECK(fake.start_calls == 1);
	CHECK_FALSE(reg.is_batch_in_flight());
	CHECK_FALSE(reg.has_pending());
	CHECK(fired == 0);
}

TEST_CASE("two loads in one batch call start once") {
	Fake fake;
	BankRegistry reg(fake.callbacks());

	reg.begin_batch();
	reg.load("a.ambank");
	reg.load("b.ambank");
	CHECK(fake.load_calls == 2);
	CHECK(fake.start_calls == 0);
	reg.end_batch();

	CHECK(fake.start_calls == 1);
	CHECK(reg.is_batch_in_flight());
	fake.finalize_result = true;
	reg.update();
	CHECK(reg.is_loaded("a.ambank"));
	CHECK(reg.is_loaded("b.ambank"));
	CHECK(fake.start_calls == 1);
}

TEST_CASE("an empty or fully failed batch does not call start") {
	Fake fake;
	BankRegistry reg(fake.callbacks());
	reg.begin_batch();
	reg.end_batch();
	CHECK(fake.start_calls == 0);

	fake.load_succeeds = false;
	reg.begin_batch();
	reg.load("a.ambank");
	reg.end_batch();
	CHECK(fake.start_calls == 0);
	CHECK_FALSE(reg.is_batch_in_flight());
}

TEST_CASE("unload of Pending bank while batch in flight is deferred until finalize") {
	Fake fake;
	BankRegistry reg(fake.callbacks());
	reg.load("a.ambank");
	reg.load("b.ambank"); // queued

	reg.unload("a.ambank");
	CHECK(fake.unloaded.empty());
	CHECK(reg.ref_count("a.ambank") == 0);
	CHECK_FALSE(reg.is_loaded("a.ambank"));

	fake.finalize_result = false;
	reg.update();
	CHECK(fake.unloaded.empty());
	CHECK(reg.ref_count("a.ambank") == 0);
	CHECK_FALSE(reg.is_loaded("a.ambank"));

	fake.finalize_result = true;
	reg.update();
	REQUIRE(fake.unloaded.size() == 1);
	CHECK(fake.unloaded[0] == 1);
	CHECK(reg.ref_count("a.ambank") == 0);
	CHECK_FALSE(reg.is_loaded("a.ambank"));
}

TEST_CASE("unload of a Loaded bank while another batch is in flight is deferred") {
	Fake fake;
	BankRegistry reg(fake.callbacks());
	reg.load("a.ambank");
	reg.load("b.ambank");
	fake.finalize_result = true;
	reg.update(); // a Loaded, b in flight
	fake.finalize_result = false;

	reg.unload("a.ambank");

	CHECK(fake.unloaded.empty());
	CHECK_FALSE(reg.is_loaded("a.ambank"));
	fake.finalize_result = true;
	reg.update();
	REQUIRE(fake.unloaded.size() == 1);
	CHECK(fake.unloaded[0] == 1);
}

TEST_CASE("unload of Queued bank never calls sdk") {
	Fake fake;
	BankRegistry reg(fake.callbacks());
	reg.load("a.ambank");
	reg.load("b.ambank");

	reg.unload("b.ambank");
	CHECK(reg.ref_count("b.ambank") == 0);

	fake.finalize_result = true;
	reg.update();

	CHECK(fake.load_calls == 1);
	CHECK(fake.start_calls == 1);
	CHECK(fake.unloaded.empty());
	CHECK_FALSE(reg.has_pending());
}

TEST_CASE("reload of a bank pending unload cancels the unload") {
	Fake fake;
	BankRegistry reg(fake.callbacks());
	int fired = 0;
	reg.load("a.ambank");
	reg.unload("a.ambank");

	CHECK(reg.load("a.ambank", [&fired](const std::string &) { ++fired; }));
	CHECK(reg.ref_count("a.ambank") == 1);
	CHECK(fake.load_calls == 1);

	fake.finalize_result = true;
	reg.update();

	CHECK(fake.unloaded.empty());
	CHECK(reg.is_loaded("a.ambank"));
	CHECK(fired == 1);
}

TEST_CASE("is_batch_in_flight reflects start/finalize") {
	Fake fake;
	BankRegistry reg(fake.callbacks());
	CHECK_FALSE(reg.is_batch_in_flight());

	reg.load("a.ambank");
	CHECK(reg.is_batch_in_flight());

	reg.update();
	CHECK(reg.is_batch_in_flight());

	fake.finalize_result = true;
	reg.update();
	CHECK_FALSE(reg.is_batch_in_flight());
}

TEST_CASE("settle finalizes without starting queued banks or firing waiters") {
	Fake fake;
	BankRegistry reg(fake.callbacks());
	int fired = 0;
	reg.load("a.ambank", [&fired](const std::string &) { ++fired; });
	reg.load("b.ambank"); // queued

	CHECK_FALSE(reg.settle());
	fake.finalize_result = true;
	CHECK(reg.settle());
	CHECK(fake.start_calls == 1);
	CHECK(fired == 0);

	reg.unload_all();
	REQUIRE(fake.unloaded.size() == 1); // b was never sent to the sdk
	CHECK(fake.unloaded[0] == 1);
}

TEST_CASE("an object may be loading while a bank is, until it has played") {
	using amplitude_godot::Playable;
	Fake fake;
	BankRegistry reg(fake.callbacks());
	CHECK_FALSE(reg.may_be_loading(Playable::Sound, 7));

	REQUIRE(reg.load("a.ambank"));
	CHECK(reg.may_be_loading(Playable::Sound, 7));
	CHECK(reg.may_be_loading(Playable::Sound, 0)); // not known to the engine yet

	reg.note_played(Playable::Sound, 7);
	CHECK_FALSE(reg.may_be_loading(Playable::Sound, 7));
	CHECK(reg.may_be_loading(Playable::Event, 7)); // another object with the same id

	// An unload may have taken the sound away.
	fake.finalize_result = true;
	reg.update();
	reg.unload("a.ambank");
	fake.finalize_result = false;
	REQUIRE(reg.load("b.ambank"));
	CHECK(reg.may_be_loading(Playable::Sound, 7));

	reg.note_played(Playable::Sound, 7);
	reg.unload_all();
	REQUIRE(reg.load("c.ambank"));
	CHECK(reg.may_be_loading(Playable::Sound, 7));
}

TEST_CASE("a deferred unload forgets what has played when it runs") {
	using amplitude_godot::Playable;
	Fake fake;
	BankRegistry reg(fake.callbacks());
	REQUIRE(reg.load("a.ambank"));
	reg.unload("a.ambank"); // deferred: the batch is in flight
	REQUIRE(reg.load("b.ambank"));
	reg.note_played(Playable::Sound, 7);
	fake.finalize_result = true;
	reg.update(); // unloads a, sends b
	CHECK(reg.may_be_loading(Playable::Sound, 7));
}
