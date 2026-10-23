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
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace amplitude_godot::editor_model {

/// A parsed JSON value. Integer tokens keep their full 64-bit precision so Amplitude ids survive.
class Json {
public:
	enum class Type { Null, Bool, Integer, Number, String, Array, Object };

	Json() = default;

	static Json make_bool(bool p_value);
	/// A non-negative integer token that fits in uint64.
	static Json make_integer(uint64_t p_value);
	static Json make_number(double p_value);
	static Json make_string(std::string p_value);
	static Json make_array(std::vector<Json> p_items);
	/// Members are kept in order; p_keys and p_values must have the same size.
	static Json make_object(std::vector<std::string> p_keys, std::vector<Json> p_values);

	Type type() const { return type_; }
	bool as_bool() const { return type_ == Type::Bool && bool_; }
	/// The value of a non-negative Integer, otherwise nullopt.
	std::optional<uint64_t> as_id() const;
	/// The value of an Integer or Number, otherwise 0.
	double as_number() const;
	/// The string, or an empty string when this is not a String.
	const std::string &as_string() const;
	/// The items, or an empty vector when this is not an Array.
	const std::vector<Json> &as_array() const;
	/// The first Object member with this key, or nullptr.
	const Json *find(std::string_view p_key) const;

private:
	Type type_ = Type::Null;
	bool bool_ = false;
	uint64_t integer_ = 0;
	double number_ = 0.0;
	std::string string_;
	std::vector<Json> items_; // Array items, or Object member values
	std::vector<std::string> keys_; // Object member keys, parallel to items_
};

struct JsonParseResult {
	std::optional<Json> value;
	std::string error;
	int line = 0; // 1-based line of the error, 0 on success
};

/// Parses a complete JSON document. Reports failures through the result; nesting deeper than 256 is an error.
JsonParseResult parse_json(std::string_view p_text);

} // namespace amplitude_godot::editor_model
