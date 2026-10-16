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

#include <SparkyStudios/Audio/Amplitude/IO/FileSystem.h>

namespace godot {
// Amplitude FileSystem over Godot's FileAccess/DirAccess. Base paths are res:// or user:// roots.
class GodotFileSystem final : public SparkyStudios::Audio::Amplitude::FileSystem {
public:
	void SetBasePath(const SparkyStudios::Audio::Amplitude::AmOsString &basePath) override;
	[[nodiscard]] const SparkyStudios::Audio::Amplitude::AmOsString &GetBasePath() const override;
	[[nodiscard]] SparkyStudios::Audio::Amplitude::AmOsString ResolvePath(const SparkyStudios::Audio::Amplitude::AmOsString &path) const override;
	[[nodiscard]] bool Exists(const SparkyStudios::Audio::Amplitude::AmOsString &path) const override;
	[[nodiscard]] bool IsDirectory(const SparkyStudios::Audio::Amplitude::AmOsString &path) const override;
	[[nodiscard]] SparkyStudios::Audio::Amplitude::AmOsString Join(const std::vector<SparkyStudios::Audio::Amplitude::AmOsString> &parts) const override;
	[[nodiscard]] std::shared_ptr<SparkyStudios::Audio::Amplitude::File> OpenFile(const SparkyStudios::Audio::Amplitude::AmOsString &path, SparkyStudios::Audio::Amplitude::eFileOpenMode mode = SparkyStudios::Audio::Amplitude::eFileOpenMode_Read) const override;
	void StartOpenFileSystem() override;
	bool TryFinalizeOpenFileSystem() override;
	void StartCloseFileSystem() override;
	bool TryFinalizeCloseFileSystem() override;

private:
	SparkyStudios::Audio::Amplitude::AmOsString _base_path;
};
} // namespace godot
