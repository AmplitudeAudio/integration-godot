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

#include "core/amplitude_config.h"

namespace godot {

/// Registers the amplitude_audio/ ProjectSettings and reads them into a plain AmplitudeConfig.
/// Plain static helper, not a Godot class: nothing is instantiated.
class AmplitudeSettings {
public:
	/// Adds every missing setting with its default, and registers its property info.
	/// Safe to call more than once; existing values are never overwritten.
	static void register_settings();

	/// Reads the settings through get_setting_with_override, so feature-tag overrides apply.
	static amplitude_godot::AmplitudeConfig read();
};

} // namespace godot
