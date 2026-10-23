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

/// Registers editor-only classes that must exist from the SCENE level (called under TOOLS_ENABLED).
void register_editor_scene_classes();

/// Registers the editor plugin and the classes that need the editor (called at the EDITOR level under TOOLS_ENABLED).
void register_editor_classes();

/// Undoes register_editor_classes() at the EDITOR level.
void unregister_editor_classes();
