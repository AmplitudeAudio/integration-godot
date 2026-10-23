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

#include <cstdint>
#include <string>

#include "editor_model/json.h"

using amplitude_godot::editor_model::Json;
using amplitude_godot::editor_model::parse_json;

TEST_CASE("json: ids keep full 64-bit precision") {
	auto r = parse_json(R"({"id":18446744073709551615})");
	REQUIRE(r.value.has_value());
	CHECK(r.value->find("id")->as_id() == UINT64_MAX);

	r = parse_json(R"({"id":1659849577})");
	REQUIRE(r.value.has_value());
	CHECK(r.value->find("id")->as_id() == 1659849577ULL);
	CHECK(r.value->find("id")->type() == Json::Type::Integer);
}

TEST_CASE("json: non-id numbers") {
	for (const char *text : {"1.5", "1e3", "-4", "\"12\"", "18446744073709551616"}) {
		const auto r = parse_json(text);
		REQUIRE(r.value.has_value());
		CHECK_FALSE(r.value->as_id().has_value());
	}
	const auto neg = parse_json("-4");
	CHECK(neg.value->type() == Json::Type::Number);
	CHECK(neg.value->as_number() == doctest::Approx(-4.0));
	CHECK(parse_json("1e3").value->as_number() == doctest::Approx(1000.0));
	CHECK(parse_json("7").value->as_number() == doctest::Approx(7.0));
	CHECK(parse_json("\"12\"").value->as_number() == 0.0);
	CHECK(parse_json("18446744073709551616").value->type() == Json::Type::Number);
}

TEST_CASE("json: string escapes") {
	CHECK(parse_json(R"("a\"b\\c\nd")").value->as_string() == "a\"b\\c\nd");
	CHECK(parse_json("\"\xC3\xA9\"").value->as_string() == "\xC3\xA9");
	CHECK(parse_json(R"("\u00e9")").value->as_string() == "\xC3\xA9");
	CHECK(parse_json(R"("\ud83d\ude00")").value->as_string() == "\xF0\x9F\x98\x80");
	CHECK(parse_json("\"\xF0\x9F\x98\x80\"").value->as_string() == "\xF0\x9F\x98\x80");
}

TEST_CASE("json: structures and literals") {
	const auto r = parse_json("{\r\n \"a\": [1, [true, false, null], {\"b\": \"x\"}],\r\n \"c\": {} }\r\n");
	REQUIRE(r.value.has_value());
	const Json *a = r.value->find("a");
	REQUIRE(a != nullptr);
	REQUIRE(a->as_array().size() == 3);
	CHECK(a->as_array()[0].as_id() == 1);
	const auto &inner = a->as_array()[1].as_array();
	CHECK(inner[0].type() == Json::Type::Bool);
	CHECK(inner[0].as_bool());
	CHECK_FALSE(inner[1].as_bool());
	CHECK(inner[2].type() == Json::Type::Null);
	CHECK(a->as_array()[2].find("b")->as_string() == "x");
	CHECK(r.value->find("c")->type() == Json::Type::Object);
	CHECK(r.value->find("missing") == nullptr);
	CHECK(a->find("x") == nullptr);
}

TEST_CASE("json: find returns the first matching member") {
	const auto r = parse_json(R"({"k":1,"k":2})");
	REQUIRE(r.value.has_value());
	CHECK(r.value->find("k")->as_id() == 1);
}

TEST_CASE("json: errors carry a 1-based line") {
	auto r = parse_json("{\n\"a\":}");
	CHECK_FALSE(r.value.has_value());
	CHECK_FALSE(r.error.empty());
	CHECK(r.line == 2);

	for (const char *text : {"{\"a\":}", "[1,2,]", "{\"a\":1,}", "\"abc", "{} x", "", "[1 2]", "tru", "01", "\"\\q\""}) {
		r = parse_json(text);
		CHECK_FALSE(r.value.has_value());
		CHECK_FALSE(r.error.empty());
		CHECK(r.line >= 1);
	}
	r = parse_json("[1,\n2,\n]");
	CHECK(r.line == 3);
}

TEST_CASE("json: depth guard") {
	const auto r = parse_json(std::string(1000, '['));
	CHECK_FALSE(r.value.has_value());
	CHECK_FALSE(r.error.empty());

	const auto ok = parse_json(std::string(200, '[') + std::string(200, ']'));
	CHECK(ok.value.has_value());
}
