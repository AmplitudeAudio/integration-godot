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

#include <godot_cpp/variant/string.hpp>

#include <SparkyStudios/Audio/Amplitude/Core/Common.h>

#include <string>

namespace godot {
// AmOsString is a std::wstring where the SDK has wide-char support (Windows) and a
// UTF-8 std::string elsewhere; these helpers hide the difference. The condition mirrors
// the SDK's own typedef.
inline SparkyStudios::Audio::Amplitude::AmOsString to_os_string(const String &p_string) {
	using SparkyStudios::Audio::Amplitude::AmOsString;
#if defined(AM_WCHAR_SUPPORTED)
	const CharWideString wide = p_string.wide_string();
	return AmOsString(wide.get_data(), static_cast<size_t>(wide.length()));
#else
	const CharString utf8 = p_string.utf8();
	return AmOsString(utf8.get_data(), static_cast<size_t>(utf8.length()));
#endif
}

inline String from_os_string(const SparkyStudios::Audio::Amplitude::AmOsString &p_string) {
#if defined(AM_WCHAR_SUPPORTED)
	return String(p_string.c_str());
#else
	return String::utf8(p_string.c_str(), static_cast<int64_t>(p_string.size()));
#endif
}
} // namespace godot
