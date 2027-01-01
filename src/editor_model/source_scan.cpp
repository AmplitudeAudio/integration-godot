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

#include "editor_model/source_scan.h"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <filesystem>
#include <tuple>
#include <vector>

namespace amplitude_godot::editor_model {

namespace {

namespace fs = std::filesystem;

// Matches kMaxFolderDepth in editor/project_index_loader.cpp.
constexpr int kMaxFolderDepth = 32;
constexpr uint64_t kFnvOffset = 14695981039346656037ULL;
constexpr uint64_t kFnvPrime = 1099511628211ULL;

struct Entry {
	std::string path;
	int64_t mtime;
	uint64_t size;
};

// The native form compares without a lossy narrow conversion on Windows.
bool is_hidden(const fs::path &p_path) {
	// A copy: filename() returns a temporary, which a reference into it would outlive.
	const fs::path::string_type name = p_path.filename().native();
	return !name.empty() && name[0] == '.';
}

std::string to_utf8(const std::u8string &p_text) {
	return std::string(p_text.begin(), p_text.end());
}

bool is_json(const fs::path &p_path) {
	std::string extension = to_utf8(p_path.extension().u8string());
	std::transform(extension.begin(), extension.end(), extension.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
	return extension == ".json";
}

void fold(uint64_t &r_hash, const std::string &p_text) {
	for (const unsigned char c : p_text) {
		r_hash = (r_hash ^ c) * kFnvPrime;
	}
	r_hash *= kFnvPrime;
}

} // namespace

std::string source_signature(const std::string &p_root_path) {
	std::vector<Entry> entries;

	std::error_code ec;
	// Godot paths are UTF-8; a narrow std::string path would be read in the ANSI code page on Windows.
	const fs::path root(std::u8string(p_root_path.begin(), p_root_path.end()));
	if (!p_root_path.empty() && fs::is_directory(root, ec) && !ec) {
		// Follows folder symlinks like DirAccess does in the index walk; the depth cap ends a symlink cycle.
		const fs::directory_options options = fs::directory_options::follow_directory_symlink | fs::directory_options::skip_permission_denied;
		fs::recursive_directory_iterator it(root, options, ec);
		const fs::recursive_directory_iterator end;
		while (!ec && it != end) {
			const fs::directory_entry &entry = *it;
			std::error_code entry_ec;
			if (entry.is_directory(entry_ec)) {
				if (is_hidden(entry.path()) || it.depth() >= kMaxFolderDepth) {
					it.disable_recursion_pending();
				}
			} else if (!entry_ec && entry.is_regular_file(entry_ec) && !entry_ec && !is_hidden(entry.path()) && is_json(entry.path())) {
				const auto mtime = entry.last_write_time(entry_ec);
				const uintmax_t size = entry_ec ? 0 : entry.file_size(entry_ec);
				if (!entry_ec) {
					entries.push_back({ to_utf8(entry.path().lexically_relative(root).generic_u8string()),
							static_cast<int64_t>(mtime.time_since_epoch().count()), static_cast<uint64_t>(size) });
				}
			}
			it.increment(ec);
		}
	}

	std::sort(entries.begin(), entries.end(), [](const Entry &a, const Entry &b) { return a.path < b.path; });
	if (entries.empty()) {
		return std::string();
	}

	uint64_t hash = kFnvOffset;
	for (const Entry &entry : entries) {
		fold(hash, entry.path);
		fold(hash, std::to_string(entry.mtime));
		fold(hash, std::to_string(entry.size));
	}
	return std::to_string(entries.size()) + ":" + std::to_string(hash);
}

} // namespace amplitude_godot::editor_model
