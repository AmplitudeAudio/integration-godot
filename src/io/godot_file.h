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

#include <godot_cpp/classes/file_access.hpp>
#include <godot_cpp/variant/string.hpp>

#include <SparkyStudios/Audio/Amplitude/IO/File.h>

namespace godot {
// Amplitude File backed by a Godot FileAccess.
class GodotFile final : public SparkyStudios::Audio::Amplitude::File {
public:
	GodotFile(const String &p_path, SparkyStudios::Audio::Amplitude::eFileOpenMode p_mode);
	~GodotFile() override;

	[[nodiscard]] SparkyStudios::Audio::Amplitude::AmOsString GetPath() const override;
	[[nodiscard]] bool Eof() const override;
	SparkyStudios::Audio::Amplitude::AmSize Read(SparkyStudios::Audio::Amplitude::AmUInt8Buffer dst, SparkyStudios::Audio::Amplitude::AmSize bytes) const override;
	SparkyStudios::Audio::Amplitude::AmSize Write(SparkyStudios::Audio::Amplitude::AmConstUInt8Buffer src, SparkyStudios::Audio::Amplitude::AmSize bytes) override;
	[[nodiscard]] SparkyStudios::Audio::Amplitude::AmSize Length() const override;
	void Seek(SparkyStudios::Audio::Amplitude::AmInt64 offset, SparkyStudios::Audio::Amplitude::eFileSeekOrigin origin) override;
	[[nodiscard]] SparkyStudios::Audio::Amplitude::AmSize Position() const override;
	[[nodiscard]] SparkyStudios::Audio::Amplitude::AmVoidPtr GetPtr() const override;
	[[nodiscard]] bool IsValid() const override;
	void Close() override;

private:
	mutable Ref<FileAccess> _file;
	String _path;
};
} // namespace godot
