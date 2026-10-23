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

#include "editor_model/json.h"

#include <cerrno>
#include <cstdlib>
#include <utility>

namespace amplitude_godot::editor_model {

namespace {
const std::string k_empty_string;
const std::vector<Json> k_empty_array;
constexpr int k_max_depth = 256;

struct ParseError {
	std::string message;
	int line;
};

class Parser {
public:
	explicit Parser(std::string_view p_text) :
			text_(p_text) {}

	// Returns an error message on failure; fills r_value on success.
	std::optional<ParseError> parse(Json &r_value) {
		skip_ws();
		if (auto err = parse_value(r_value, 0)) {
			return err;
		}
		skip_ws();
		if (pos_ < text_.size()) {
			return fail("unexpected trailing characters");
		}
		return std::nullopt;
	}

private:
	std::string_view text_;
	size_t pos_ = 0;

	ParseError make_error(const std::string &p_message) const {
		int line = 1;
		const size_t end = pos_ < text_.size() ? pos_ : text_.size();
		for (size_t i = 0; i < end; ++i) {
			if (text_[i] == '\n') {
				++line;
			}
		}
		return { p_message, line };
	}

	std::optional<ParseError> fail(const std::string &p_message) const { return make_error(p_message); }

	bool at_end() const { return pos_ >= text_.size(); }
	char peek() const { return text_[pos_]; }

	void skip_ws() {
		while (!at_end() && (peek() == ' ' || peek() == '\t' || peek() == '\n' || peek() == '\r')) {
			++pos_;
		}
	}

	std::optional<ParseError> parse_value(Json &r_value, int p_depth) {
		if (at_end()) {
			return fail("unexpected end of input");
		}
		switch (peek()) {
			case '{':
				return parse_object(r_value, p_depth);
			case '[':
				return parse_array(r_value, p_depth);
			case '"': {
				std::string s;
				if (auto err = parse_string(s)) {
					return err;
				}
				r_value = Json::make_string(std::move(s));
				return std::nullopt;
			}
			case 't':
				return parse_literal("true", Json::make_bool(true), r_value);
			case 'f':
				return parse_literal("false", Json::make_bool(false), r_value);
			case 'n':
				return parse_literal("null", Json(), r_value);
			default:
				return parse_number(r_value);
		}
	}

	std::optional<ParseError> parse_literal(std::string_view p_word, Json p_result, Json &r_value) {
		if (text_.substr(pos_, p_word.size()) != p_word) {
			return fail("invalid literal");
		}
		pos_ += p_word.size();
		r_value = std::move(p_result);
		return std::nullopt;
	}

	std::optional<ParseError> parse_number(Json &r_value) {
		const size_t start = pos_;
		bool negative = false;
		bool integral = true;
		if (peek() == '-') {
			negative = true;
			++pos_;
		}
		if (at_end() || !is_digit(peek())) {
			return fail("invalid number");
		}
		if (peek() == '0') {
			++pos_;
			if (!at_end() && is_digit(peek())) {
				return fail("leading zeros are not allowed");
			}
		} else {
			while (!at_end() && is_digit(peek())) {
				++pos_;
			}
		}
		if (!at_end() && peek() == '.') {
			integral = false;
			++pos_;
			if (at_end() || !is_digit(peek())) {
				return fail("invalid number");
			}
			while (!at_end() && is_digit(peek())) {
				++pos_;
			}
		}
		if (!at_end() && (peek() == 'e' || peek() == 'E')) {
			integral = false;
			++pos_;
			if (!at_end() && (peek() == '+' || peek() == '-')) {
				++pos_;
			}
			if (at_end() || !is_digit(peek())) {
				return fail("invalid number");
			}
			while (!at_end() && is_digit(peek())) {
				++pos_;
			}
		}

		const std::string token(text_.substr(start, pos_ - start));
		if (integral && !negative) {
			errno = 0;
			char *end = nullptr;
			const unsigned long long value = std::strtoull(token.c_str(), &end, 10);
			if (errno != ERANGE) {
				r_value = Json::make_integer(static_cast<uint64_t>(value));
				return std::nullopt;
			}
		}
		r_value = Json::make_number(std::strtod(token.c_str(), nullptr));
		return std::nullopt;
	}

	static bool is_digit(char p_c) { return p_c >= '0' && p_c <= '9'; }

	static int hex_value(char p_c) {
		if (p_c >= '0' && p_c <= '9') {
			return p_c - '0';
		}
		if (p_c >= 'a' && p_c <= 'f') {
			return p_c - 'a' + 10;
		}
		if (p_c >= 'A' && p_c <= 'F') {
			return p_c - 'A' + 10;
		}
		return -1;
	}

	std::optional<ParseError> parse_hex4(uint32_t &r_unit) {
		if (pos_ + 4 > text_.size()) {
			return fail("invalid unicode escape");
		}
		uint32_t unit = 0;
		for (int i = 0; i < 4; ++i) {
			const int v = hex_value(text_[pos_ + i]);
			if (v < 0) {
				return fail("invalid unicode escape");
			}
			unit = (unit << 4) | static_cast<uint32_t>(v);
		}
		pos_ += 4;
		r_unit = unit;
		return std::nullopt;
	}

	static void append_utf8(std::string &r_out, uint32_t p_cp) {
		if (p_cp < 0x80) {
			r_out += static_cast<char>(p_cp);
		} else if (p_cp < 0x800) {
			r_out += static_cast<char>(0xC0 | (p_cp >> 6));
			r_out += static_cast<char>(0x80 | (p_cp & 0x3F));
		} else if (p_cp < 0x10000) {
			r_out += static_cast<char>(0xE0 | (p_cp >> 12));
			r_out += static_cast<char>(0x80 | ((p_cp >> 6) & 0x3F));
			r_out += static_cast<char>(0x80 | (p_cp & 0x3F));
		} else {
			r_out += static_cast<char>(0xF0 | (p_cp >> 18));
			r_out += static_cast<char>(0x80 | ((p_cp >> 12) & 0x3F));
			r_out += static_cast<char>(0x80 | ((p_cp >> 6) & 0x3F));
			r_out += static_cast<char>(0x80 | (p_cp & 0x3F));
		}
	}

	std::optional<ParseError> parse_unicode_escape(std::string &r_out) {
		uint32_t unit = 0;
		if (auto err = parse_hex4(unit)) {
			return err;
		}
		if (unit >= 0xD800 && unit <= 0xDBFF) {
			if (pos_ + 2 > text_.size() || text_[pos_] != '\\' || text_[pos_ + 1] != 'u') {
				return fail("unpaired surrogate in unicode escape");
			}
			pos_ += 2;
			uint32_t low = 0;
			if (auto err = parse_hex4(low)) {
				return err;
			}
			if (low < 0xDC00 || low > 0xDFFF) {
				return fail("invalid surrogate pair");
			}
			unit = 0x10000 + ((unit - 0xD800) << 10) + (low - 0xDC00);
		} else if (unit >= 0xDC00 && unit <= 0xDFFF) {
			return fail("unpaired surrogate in unicode escape");
		}
		append_utf8(r_out, unit);
		return std::nullopt;
	}

	std::optional<ParseError> parse_string(std::string &r_out) {
		++pos_; // opening quote
		while (true) {
			if (at_end()) {
				return fail("unterminated string");
			}
			const char c = text_[pos_++];
			if (c == '"') {
				return std::nullopt;
			}
			if (static_cast<unsigned char>(c) < 0x20) {
				--pos_;
				return fail("control character in string");
			}
			if (c != '\\') {
				r_out += c;
				continue;
			}
			if (at_end()) {
				return fail("unterminated string");
			}
			const char e = text_[pos_++];
			switch (e) {
				case '"': r_out += '"'; break;
				case '\\': r_out += '\\'; break;
				case '/': r_out += '/'; break;
				case 'b': r_out += '\b'; break;
				case 'f': r_out += '\f'; break;
				case 'n': r_out += '\n'; break;
				case 'r': r_out += '\r'; break;
				case 't': r_out += '\t'; break;
				case 'u':
					if (auto err = parse_unicode_escape(r_out)) {
						return err;
					}
					break;
				default:
					--pos_;
					return fail("invalid escape sequence");
			}
		}
	}

	std::optional<ParseError> parse_array(Json &r_value, int p_depth) {
		if (p_depth >= k_max_depth) {
			return fail("nesting is too deep");
		}
		++pos_; // [
		std::vector<Json> items;
		skip_ws();
		if (!at_end() && peek() == ']') {
			++pos_;
			r_value = Json::make_array(std::move(items));
			return std::nullopt;
		}
		while (true) {
			skip_ws();
			Json item;
			if (auto err = parse_value(item, p_depth + 1)) {
				return err;
			}
			items.push_back(std::move(item));
			skip_ws();
			if (at_end()) {
				return fail("unterminated array");
			}
			if (peek() == ',') {
				++pos_;
				continue;
			}
			if (peek() == ']') {
				++pos_;
				r_value = Json::make_array(std::move(items));
				return std::nullopt;
			}
			return fail("expected ',' or ']'");
		}
	}

	std::optional<ParseError> parse_object(Json &r_value, int p_depth) {
		if (p_depth >= k_max_depth) {
			return fail("nesting is too deep");
		}
		++pos_; // {
		std::vector<std::string> keys;
		std::vector<Json> values;
		skip_ws();
		if (!at_end() && peek() == '}') {
			++pos_;
			r_value = Json::make_object(std::move(keys), std::move(values));
			return std::nullopt;
		}
		while (true) {
			skip_ws();
			if (at_end() || peek() != '"') {
				return fail("expected a string key");
			}
			std::string key;
			if (auto err = parse_string(key)) {
				return err;
			}
			skip_ws();
			if (at_end() || peek() != ':') {
				return fail("expected ':'");
			}
			++pos_;
			skip_ws();
			Json value;
			if (auto err = parse_value(value, p_depth + 1)) {
				return err;
			}
			keys.push_back(std::move(key));
			values.push_back(std::move(value));
			skip_ws();
			if (at_end()) {
				return fail("unterminated object");
			}
			if (peek() == ',') {
				++pos_;
				continue;
			}
			if (peek() == '}') {
				++pos_;
				r_value = Json::make_object(std::move(keys), std::move(values));
				return std::nullopt;
			}
			return fail("expected ',' or '}'");
		}
	}
};
} // namespace

Json Json::make_bool(bool p_value) {
	Json j;
	j.type_ = Type::Bool;
	j.bool_ = p_value;
	return j;
}

Json Json::make_integer(uint64_t p_value) {
	Json j;
	j.type_ = Type::Integer;
	j.integer_ = p_value;
	j.number_ = static_cast<double>(p_value);
	return j;
}

Json Json::make_number(double p_value) {
	Json j;
	j.type_ = Type::Number;
	j.number_ = p_value;
	return j;
}

Json Json::make_string(std::string p_value) {
	Json j;
	j.type_ = Type::String;
	j.string_ = std::move(p_value);
	return j;
}

Json Json::make_array(std::vector<Json> p_items) {
	Json j;
	j.type_ = Type::Array;
	j.items_ = std::move(p_items);
	return j;
}

Json Json::make_object(std::vector<std::string> p_keys, std::vector<Json> p_values) {
	Json j;
	j.type_ = Type::Object;
	j.keys_ = std::move(p_keys);
	j.items_ = std::move(p_values);
	return j;
}

std::optional<uint64_t> Json::as_id() const {
	if (type_ != Type::Integer) {
		return std::nullopt;
	}
	return integer_;
}

double Json::as_number() const {
	return (type_ == Type::Integer || type_ == Type::Number) ? number_ : 0.0;
}

const std::string &Json::as_string() const {
	return type_ == Type::String ? string_ : k_empty_string;
}

const std::vector<Json> &Json::as_array() const {
	return type_ == Type::Array ? items_ : k_empty_array;
}

const Json *Json::find(std::string_view p_key) const {
	if (type_ != Type::Object) {
		return nullptr;
	}
	for (size_t i = 0; i < keys_.size(); ++i) {
		if (keys_[i] == p_key) {
			return &items_[i];
		}
	}
	return nullptr;
}

JsonParseResult parse_json(std::string_view p_text) {
	JsonParseResult result;
	// The extension builds without exceptions; the parser reports every failure through the result.
	Json value;
	Parser parser(p_text);
	if (auto err = parser.parse(value)) {
		result.error = err->message;
		result.line = err->line;
	} else {
		result.value = std::move(value);
	}
	return result;
}

} // namespace amplitude_godot::editor_model
