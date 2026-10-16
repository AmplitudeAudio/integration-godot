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

#include "amplitude_logger.h"

#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

using namespace SparkyStudios::Audio::Amplitude;

namespace godot {
void GodotLogger::Log(eLogMessageLevel level, const char *file, int line, const AmString &message) {
	const String text = String("[Amplitude] ") + String::utf8(message.c_str(), static_cast<int64_t>(message.size()));

	switch (level) {
		case eLogMessageLevel_Debug:
			UtilityFunctions::print_verbose(text);
			break;

		case eLogMessageLevel_Info:
		case eLogMessageLevel_Success:
			UtilityFunctions::print(text);
			break;

		case eLogMessageLevel_Warning:
			UtilityFunctions::push_warning(text);
			break;

		case eLogMessageLevel_Error:
		case eLogMessageLevel_Critical:
		default:
			UtilityFunctions::push_error(text);
			break;
	}
	(void)file;
	(void)line;
}
} // namespace godot
