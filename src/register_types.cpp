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

#include "register_types.h"

#include "amplitude.h"
#include "core/amplitude_settings.h"
#include "runtime/amplitude_runtime.h"
#include "runtime/amplitude_service.h"
#include "scene/amplitude_sound_bank.h"
#include "scene/amplitude_entity_node.h"
#include "scene/amplitude_emitter.h"
#include "scene/amplitude_event.h"
#include "scene/amplitude_instance_generators.h"
#include "scene/amplitude_listener.h"
#include "scene/amplitude_obstruction.h"
#include "scene/amplitude_environment.h"
#include "scene/amplitude_room.h"
#include "scene/amplitude_sound_instance.h"
#include "types/amplitude_channel.h"
#include "types/amplitude_event_handle.h"
#include "types/amplitude_refs.h"
#include "types/amplitude_wall_material.h"

#ifdef TOOLS_ENABLED
#include "editor/editor_registration.h"
#endif

#include <gdextension_interface.h>
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/godot.hpp>

using namespace godot;

namespace {
Amplitude *g_amplitude = nullptr;
}

void initialize_amplitude_module(ModuleInitializationLevel p_level) {
#ifdef TOOLS_ENABLED
	if (p_level == MODULE_INITIALIZATION_LEVEL_EDITOR) {
		register_editor_classes();
		return;
	}
#endif
	if (p_level != MODULE_INITIALIZATION_LEVEL_SCENE) {
		return;
	}

	GDREGISTER_ABSTRACT_CLASS(Amplitude); // created natively only: scripts must not instantiate the singleton
	GDREGISTER_ABSTRACT_CLASS(AmplitudeRef);
	GDREGISTER_CLASS(AmplitudeSoundObjectRef);
	GDREGISTER_CLASS(AmplitudeEventRef);
	GDREGISTER_CLASS(AmplitudeEffectRef);
	GDREGISTER_CLASS(AmplitudeRtpcRef);
	GDREGISTER_CLASS(AmplitudeSwitchRef);
	GDREGISTER_CLASS(AmplitudeBusRef);
	GDREGISTER_CLASS(AmplitudeSoundBankRef);
	GDREGISTER_ABSTRACT_CLASS(AmplitudeChannel); // created natively only
	GDREGISTER_ABSTRACT_CLASS(AmplitudeEventHandle);
	GDREGISTER_CLASS(AmplitudeRuntimeNode);
	GDREGISTER_CLASS(AmplitudeSoundBank);
	GDREGISTER_CLASS(AmplitudeEntity2D);
	GDREGISTER_CLASS(AmplitudeEntity3D);
	GDREGISTER_CLASS(AmplitudeEmitter2D);
	GDREGISTER_CLASS(AmplitudeEmitter3D);
	GDREGISTER_CLASS(AmplitudeSoundInstance2D);
	GDREGISTER_CLASS(AmplitudeSoundInstance3D);
	GDREGISTER_CLASS(AmplitudePointInstanceGenerator2D);
	GDREGISTER_CLASS(AmplitudePointInstanceGenerator3D);
	GDREGISTER_CLASS(AmplitudePathInstanceGenerator2D);
	GDREGISTER_CLASS(AmplitudePathInstanceGenerator3D);
	GDREGISTER_CLASS(AmplitudeEvent2D);
	GDREGISTER_CLASS(AmplitudeEvent3D);
	GDREGISTER_CLASS(AmplitudeObstruction);
	GDREGISTER_CLASS(AmplitudeListener2D);
	GDREGISTER_CLASS(AmplitudeListener3D);
	GDREGISTER_CLASS(AmplitudeEnvironment2D);
	GDREGISTER_CLASS(AmplitudeEnvironment3D);
	GDREGISTER_CLASS(AmplitudeWallMaterial);
	GDREGISTER_CLASS(AmplitudeRoom2D);
	GDREGISTER_CLASS(AmplitudeRoom3D);

#ifdef TOOLS_ENABLED
	register_editor_scene_classes();
#endif

	// Settings exist in both the editor and the game; the engine itself is never started here.
	AmplitudeSettings::register_settings();

	g_amplitude = memnew(Amplitude);
	Engine::get_singleton()->register_singleton("Amplitude", g_amplitude);
}

void uninitialize_amplitude_module(ModuleInitializationLevel p_level) {
#ifdef TOOLS_ENABLED
	if (p_level == MODULE_INITIALIZATION_LEVEL_EDITOR) {
		unregister_editor_classes();
		return;
	}
#endif
	if (p_level != MODULE_INITIALIZATION_LEVEL_SCENE) {
		return;
	}

	amplitude_godot::AmplitudeService::get().shutdown();
	if (g_amplitude != nullptr) {
		Engine::get_singleton()->unregister_singleton("Amplitude");
		memdelete(g_amplitude);
		g_amplitude = nullptr;
	}
}

extern "C" GDExtensionBool GDE_EXPORT amplitude_init(GDExtensionInterfaceGetProcAddress p_get_proc_address, const GDExtensionClassLibraryPtr p_library, GDExtensionInitialization *r_initialization) {
	GDExtensionBinding::InitObject init_object(p_get_proc_address, p_library, r_initialization);

	init_object.register_initializer(initialize_amplitude_module);
	init_object.register_terminator(uninitialize_amplitude_module);
	init_object.set_minimum_library_initialization_level(MODULE_INITIALIZATION_LEVEL_SCENE);

	return init_object.init();
}
