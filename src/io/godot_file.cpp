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

#include "godot_file.h"

#include "string_utils.h"

#include <godot_cpp/variant/packed_byte_array.hpp>

using namespace SparkyStudios::Audio::Amplitude;

namespace godot {
GodotFile::GodotFile(const String &p_path, eFileOpenMode p_mode) :
		_path(p_path) {
	switch (p_mode) {
		case eFileOpenMode_Read:
			_file = FileAccess::open(p_path, FileAccess::READ);
			break;

		case eFileOpenMode_Write:
			_file = FileAccess::open(p_path, FileAccess::WRITE);
			break;

		case eFileOpenMode_ReadWrite:
			// Truncates existing content, like fopen "w+".
			_file = FileAccess::open(p_path, FileAccess::WRITE_READ);
			break;

		case eFileOpenMode_Append:
		case eFileOpenMode_ReadAppend:
			// Godot cannot emulate fopen "a" (append on every write); seek to the end once at open.
			_file = FileAccess::open(p_path, FileAccess::READ_WRITE);
			if (_file.is_null()) {
				_file = FileAccess::open(p_path, FileAccess::WRITE_READ);
			}
			if (_file.is_valid()) {
				_file->seek_end();
			}
			break;
	}
}

GodotFile::~GodotFile() {
	Close();
}

AmOsString GodotFile::GetPath() const {
	return IsValid() ? to_os_string(_file->get_path_absolute()) : to_os_string(_path);
}

bool GodotFile::Eof() const {
	return !IsValid() || _file->eof_reached() || _file->get_position() >= _file->get_length();
}

AmSize GodotFile::Read(AmUInt8Buffer dst, AmSize bytes) const {
	if (!IsValid() || dst == nullptr || bytes == 0) {
		return 0;
	}
	return static_cast<AmSize>(_file->get_buffer(dst, static_cast<int64_t>(bytes)));
}

AmSize GodotFile::Write(AmConstUInt8Buffer src, AmSize bytes) {
	if (!IsValid() || src == nullptr || bytes == 0) {
		return 0;
	}
	_file->store_buffer(src, static_cast<int64_t>(bytes));
	return _file->get_error() == OK ? bytes : 0;
}

AmSize GodotFile::Length() const {
	return IsValid() ? static_cast<AmSize>(_file->get_length()) : 0;
}

void GodotFile::Seek(AmInt64 offset, eFileSeekOrigin origin) {
	if (!IsValid()) {
		return;
	}

	AmInt64 target = 0;
	switch (origin) {
		case eFileSeekOrigin_Start:
			target = offset;
			break;

		case eFileSeekOrigin_Current:
			target = static_cast<AmInt64>(_file->get_position()) + offset;
			break;

		case eFileSeekOrigin_End:
			target = static_cast<AmInt64>(_file->get_length()) + offset;
			break;
	}

	if (target < 0) {
		return; // like a failing fseeko: keep the current position
	}
	_file->seek(static_cast<uint64_t>(target));
}

AmSize GodotFile::Position() const {
	return IsValid() ? static_cast<AmSize>(_file->get_position()) : 0;
}

AmVoidPtr GodotFile::GetPtr() const {
	return nullptr;
}

bool GodotFile::IsValid() const {
	return _file.is_valid() && _file->is_open();
}

void GodotFile::Close() {
	if (_file.is_valid()) {
		if (_file->is_open()) {
			_file->close();
		}
		_file.unref();
	}
}
} // namespace godot
