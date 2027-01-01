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

#include "editor_model/source_scan.h"

#include <chrono>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>

using namespace amplitude_godot::editor_model;
namespace fs = std::filesystem;

namespace {

struct TempTree {
	fs::path root;

	TempTree() {
		static int counter = 0;
		root = fs::temp_directory_path() / ("amplitude_source_scan_" + std::to_string(++counter) + "_" + std::to_string(reinterpret_cast<std::uintptr_t>(this)));
		std::error_code ec;
		fs::remove_all(root, ec);
		fs::create_directories(root, ec);
	}

	~TempTree() {
		std::error_code ec;
		fs::remove_all(root, ec);
	}

	fs::path write(const std::string &p_relative, const std::string &p_content) const {
		// UTF-8, as for source_signature: Windows reads a std::string in the ANSI code page.
		const fs::path path = root / std::u8string(p_relative.begin(), p_relative.end());
		std::error_code ec;
		fs::create_directories(path.parent_path(), ec);
		std::ofstream(path, std::ios::binary) << p_content;
		return path;
	}

	std::string signature() const { return source_signature(root.string()); }
};

} // namespace

TEST_CASE("source_signature is stable for an unchanged tree") {
	TempTree tree;
	tree.write("a.json", "{}");
	CHECK(tree.signature() == tree.signature());
}

TEST_CASE("source_signature of a missing root is constant and differs from a populated tree") {
	TempTree tree;
	const std::string missing_a = source_signature((tree.root / "missing_a").string());
	const std::string missing_b = source_signature((tree.root / "missing_b").string());
	CHECK(missing_a == missing_b);
	CHECK(source_signature("") == missing_a);

	tree.write("a.json", "{}");
	CHECK(tree.signature() != missing_a);
}

TEST_CASE("source_signature reacts to json files only") {
	TempTree tree;
	tree.write("a.json", "{}");
	const std::string before = tree.signature();

	tree.write("notes.txt", "hello");
	CHECK(tree.signature() == before);

	tree.write("b.json", "{}");
	CHECK(tree.signature() != before);
}

TEST_CASE("source_signature changes when a json is renamed") {
	TempTree tree;
	const fs::path path = tree.write("a.json", "{}");
	const std::string before = tree.signature();

	std::error_code ec;
	fs::rename(path, tree.root / "b.json", ec);
	REQUIRE_FALSE(ec);
	CHECK(tree.signature() != before);
}

TEST_CASE("source_signature sees a same-length edit through the modification time") {
	TempTree tree;
	const fs::path path = tree.write("a.json", "{\"a\":1}");
	std::error_code ec;
	const auto base = fs::last_write_time(path, ec);
	REQUIRE_FALSE(ec);
	const std::string before = tree.signature();

	tree.write("a.json", "{\"a\":2}");
	// Seconds apart: FAT and HFS+ store coarse timestamps.
	fs::last_write_time(path, base + std::chrono::seconds(2), ec);
	REQUIRE_FALSE(ec);
	CHECK(tree.signature() != before);
}

TEST_CASE("source_signature ignores hidden folders and counts nested ones") {
	TempTree tree;
	tree.write("a.json", "{}");
	const std::string before = tree.signature();

	tree.write(".hidden/h.json", "{}");
	CHECK(tree.signature() == before);

	tree.write("sub/deeper/n.json", "{}");
	CHECK(tree.signature() != before);
}

TEST_CASE("source_signature follows symlinked folders like the index walk and survives a cycle") {
	TempTree tree;
	TempTree linked;
	const fs::path target = linked.write("l.json", "{}");
	std::error_code ec;
	fs::create_directory_symlink(linked.root, tree.root / "link", ec);
	if (ec) {
		// Windows without the symlink privilege.
		MESSAGE("symlinks unavailable, skipped");
		return;
	}
	fs::create_directory_symlink(tree.root, tree.root / "loop", ec);
	REQUIRE_FALSE(ec);
	const std::string before = tree.signature();
	CHECK(before != source_signature((tree.root / "missing").string()));

	const auto base = fs::last_write_time(target, ec);
	REQUIRE_FALSE(ec);
	fs::last_write_time(target, base + std::chrono::seconds(2), ec);
	REQUIRE_FALSE(ec);
	CHECK(tree.signature() != before);
}

TEST_CASE("source_signature ignores hidden files like the index walk") {
	TempTree tree;
	tree.write("a.json", "{}");
	const std::string before = tree.signature();

	tree.write("._a.json", "{}");
	tree.write("sub/.#b.json", "{}");
	CHECK(tree.signature() == before);
}

TEST_CASE("source_signature matches the extension case-insensitively and sees a deletion") {
	TempTree tree;
	tree.write("a.json", "{}");
	const std::string before = tree.signature();

	const fs::path upper = tree.write("B.JSON", "{}");
	const std::string with_upper = tree.signature();
	CHECK(with_upper != before);

	std::error_code ec;
	fs::remove(upper, ec);
	REQUIRE_FALSE(ec);
	CHECK(tree.signature() == before);
}

TEST_CASE("source_signature reads a UTF-8 root path") {
	TempTree tree;
	const std::string missing = source_signature((tree.root / "missing").string());
	tree.write("caf\xc3\xa9/a.json", "{}");
	CHECK(source_signature(tree.root.string() + "/caf\xc3\xa9") != missing);
}

TEST_CASE("source_signature stops at 32 folder levels like the index walk") {
	TempTree tree;
	std::string folders;
	for (int i = 0; i < 32; i++) {
		folders += "d/";
	}
	tree.write(folders + "kept.json", "{}");
	const std::string kept = tree.signature();
	CHECK(kept != source_signature((tree.root / "missing").string()));

	tree.write(folders + "d/skipped.json", "{}");
	CHECK(tree.signature() == kept);
}
