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

#include "runtime/amplitude_service.h"

#include "core/amplitude_logger.h"
#include "core/amplitude_memory_allocator.h"
#include "io/godot_file_system.h"
#include "io/string_utils.h"
#include "runtime/node_entity_registry.h"
#include "runtime/spatial_runtime.h"

#include <godot_cpp/classes/dir_access.hpp>
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/file_access.hpp>
#include <godot_cpp/classes/os.hpp>
#include <godot_cpp/classes/project_settings.hpp>
#include <godot_cpp/classes/time.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

#include <SparkyStudios/Audio/Amplitude/Amplitude.h>
#include <SparkyStudios/Audio/Amplitude/IO/PackageFileSystem.h>

#include <algorithm>
#include <memory>
#include <vector>

namespace am = SparkyStudios::Audio::Amplitude;

// The SDK does not load SDK plugins on mobile platforms.
#if !defined(AM_PLUGINS_UNSUPPORTED) && (AM_PLATFORM_IOS || AM_PLATFORM_ANDROID)
#define AM_PLUGINS_UNSUPPORTED
#endif

#if defined(DEBUG_ENABLED)
constexpr bool kDebugBuild = true;
#else
constexpr bool kDebugBuild = false;
#endif

namespace amplitude_godot {

struct AmplitudeService::Impl {
	std::unique_ptr<godot::GodotLogger> logger;
	std::shared_ptr<am::FileSystem> file_system;
	am::Entity global_entity;
	// Declared before node_entities: the registry's entity cores unregister from the spatial processor when they die,
	// so it must be destroyed after them.
	godot::SpatialRuntime spatial;
	godot::NodeEntityRegistry node_entities;
};

namespace {
godot::String to_godot(const std::string &s) {
	return godot::String::utf8(s.c_str(), static_cast<int64_t>(s.size()));
}

#if !defined(AM_PLUGINS_UNSUPPORTED)
godot::String platform_folder() {
	return godot::OS::get_singleton()->get_name().to_lower().replace(" ", "");
}

// Folders an exported game searches for plugins: the executable's, plus Contents/Frameworks on macOS.
std::vector<godot::String> exported_default_dirs() {
	godot::OS *os = godot::OS::get_singleton();
	const godot::String exe_dir = os->get_executable_path().get_base_dir();
	std::vector<godot::String> dirs{ exe_dir };
	if (os->get_name() == "macOS") {
		// Exported macOS apps keep dependencies in <app>/Contents/Frameworks, next to Contents/MacOS.
		dirs.push_back(exe_dir.path_join("../Frameworks").simplify_path());
	}
	return dirs;
}

std::vector<am::AmOsString> default_plugin_search_paths() {
	godot::OS *os = godot::OS::get_singleton();
	if (os->has_feature("editor")) {
		// One folder per architecture: bin/<platform>/<arch>.
		const godot::String dir = "res://addons/AmplitudeAudio/bin/" + platform_folder() + "/" + godot::Engine::get_singleton()->get_architecture_name();
		return { godot::to_os_string(godot::ProjectSettings::get_singleton()->globalize_path(dir)) };
	}
	std::vector<am::AmOsString> paths;
	for (const godot::String &dir : exported_default_dirs()) {
		paths.push_back(godot::to_os_string(dir));
	}
	return paths;
}
#endif
/// The SDK takes one callback, without user data. It runs on the main thread when the device opens or closes, and on a
/// thread of the audio backend when the system changes the device.
void on_device_notification(am::eDeviceNotification p_notification, const am::DeviceDescription &p_device, am::Driver *) {
	AmplitudeService::get().post_device_change(static_cast<int>(p_notification), p_device.mDeviceName);
}

} // namespace

AmplitudeService &AmplitudeService::get() {
	static AmplitudeService instance;
	return instance;
}

AmplitudeService::AmplitudeService() :
		m_impl(std::make_unique<Impl>()),
		m_banks(BankCallbacks{
				[](const std::string &file) -> std::optional<uint64_t> {
					am::AmBankID id = am::kAmInvalidObjectId;
					if (amEngine->LoadSoundBank(godot::to_os_string(to_godot(file)), id)) {
						return static_cast<uint64_t>(id);
					}
					return std::nullopt;
				},
				[](uint64_t id) { amEngine->UnloadSoundBank(static_cast<am::AmBankID>(id)); },
				[]() { amEngine->StartLoadSoundFiles(); },
				[]() { return amEngine->TryFinalizeLoadSoundFiles(); },
		}) {}

AmplitudeService::~AmplitudeService() = default;

const am::Entity &AmplitudeService::global_entity() const {
	return m_impl->global_entity;
}

godot::NodeEntityRegistry &AmplitudeService::node_entities() {
	return m_impl->node_entities;
}

godot::SpatialRuntime &AmplitudeService::spatial() {
	return m_impl->spatial;
}

bool AmplitudeService::is_running() const {
	return m_running;
}

BankRegistry &AmplitudeService::banks() {
	return m_banks;
}

void AmplitudeService::post(std::function<void()> fn) {
	m_queue.post(std::move(fn));
}

uint64_t AmplitudeService::session() const {
	return m_session.load();
}

CallbackRegistry &AmplitudeService::callbacks() {
	return m_callbacks;
}

void AmplitudeService::post_callback(uint64_t token, int event_code) {
	// Audio thread: look up and copy the weak_ptr under the registry lock, then hand off.
	std::weak_ptr<CallbackState> weak = m_callbacks.find(token);
	post([this, weak, event_code] {
		const std::shared_ptr<CallbackState> state = weak.lock();
		if (state == nullptr || !m_running || state->session() != m_session.load()) {
			return;
		}
		state->deliver(event_code);
	});
}

void AmplitudeService::post_device_change(int notification, const std::string &device_name) {
	// No session check here: startup() empties the queue before opening a device, and tick() drops what an ended session left.
	post([this, notification, device_name] {
		if (m_on_device_changed) {
			m_on_device_changed(notification, device_name);
		}
	});
}

const AmplitudeConfig &AmplitudeService::config() const {
	return m_config;
}

const char *AmplitudeService::file_system_kind() const {
	return m_running ? m_fs_kind : "none";
}

void AmplitudeService::register_client(Client *client) {
	if (client == nullptr || std::find(m_clients.begin(), m_clients.end(), client) != m_clients.end()) {
		return;
	}
	m_clients.push_back(client);
	if (m_running) {
		client->on_engine_started();
	}
}

void AmplitudeService::unregister_client(Client *client) {
	m_clients.erase(std::remove(m_clients.begin(), m_clients.end(), client), m_clients.end());
}

void AmplitudeService::set_bank_listeners(BankListener loaded, BankListener unloaded) {
	m_on_bank_loaded = std::move(loaded);
	m_on_bank_unloaded = std::move(unloaded);
}

void AmplitudeService::set_device_listener(DeviceListener listener) {
	m_on_device_changed = std::move(listener);
}

godot::Error AmplitudeService::load_bank(const std::string &file) {
	if (!m_running) {
		return godot::ERR_UNCONFIGURED;
	}
	return load_bank_impl(file);
}

godot::Error AmplitudeService::load_bank_impl(const std::string &file) {
	// The public "loaded" notification marks a bank transition to Loaded, so only the request that
	// creates the bank carries a waiter; a ref bump on a known bank never re-emits it.
	std::function<void(const std::string &)> waiter;
	if (m_banks.ref_count(file) == 0) {
		waiter = [this](const std::string &loaded) {
			if (m_starting) {
				// Not running yet: deliver after engine_started so handlers see a running engine.
				m_deferred_loaded.push_back(loaded);
			} else if (m_running && m_on_bank_loaded) {
				m_on_bank_loaded(loaded);
			}
		};
	}
	const bool ok = m_banks.load(file, std::move(waiter));
	return ok ? godot::OK : godot::ERR_CANT_OPEN;
}

void AmplitudeService::unload_bank(const std::string &file) {
	if (!m_running) {
		return;
	}
	// "unloaded" pairs with "loaded": a bank that never reached Loaded (still queued or loading)
	// was never announced, so its removal is not either.
	const bool was_loaded = m_banks.is_loaded(file);
	m_banks.unload(file);
	if (m_starting) {
		// Init banks are announced after engine_started; one unloaded in the meantime is never announced.
		if (m_banks.ref_count(file) == 0) {
			m_deferred_loaded.erase(std::remove(m_deferred_loaded.begin(), m_deferred_loaded.end(), file), m_deferred_loaded.end());
		}
		return;
	}
	if (was_loaded && m_banks.ref_count(file) == 0 && m_on_bank_unloaded) {
		m_on_bank_unloaded(file);
	}
}

bool AmplitudeService::poll_until(const std::function<bool()> &done) const {
	godot::Time *time = godot::Time::get_singleton();
	const uint64_t deadline = time->get_ticks_msec() + static_cast<uint64_t>(std::max(0, m_config.file_system_timeout_ms));
	while (!done()) {
		if (time->get_ticks_msec() >= deadline) {
			return false;
		}
		godot::OS::get_singleton()->delay_usec(1000);
	}
	return true;
}

godot::Error AmplitudeService::fail(godot::Error err, const char *step, const std::string &path) {
	godot::UtilityFunctions::push_error(godot::String("[Amplitude] startup failed at ") + step + ": " + to_godot(path));
	return err;
}

godot::Error AmplitudeService::startup(const AmplitudeConfig &cfg) {
	if (m_shutting_down) {
		return godot::ERR_BUSY;
	}
	if (m_running) {
		return godot::ERR_ALREADY_IN_USE;
	}

	// Posts that arrived after the previous session's teardown must not leak into this one.
	m_queue.clear();

	// 1. Configuration.
	m_config = cfg;
	Stage stage = Stage::None;

	// 2. Memory. Must come first: the engine instance and every SDK object allocate through it.
	am::MemoryManager::Initialize(std::make_unique<godot::GodotMemoryAllocator>());
	stage = Stage::Memory;

	// 3. Logger. Set before the engine is created, as the SDK requires.
	m_impl->logger = std::make_unique<godot::GodotLogger>();
	am::Logger::SetLogger(m_impl->logger.get());
	stage = Stage::Logger;

	// 4. File system: a package when "<build_path>.ampk" exists, loose files otherwise.
	const std::string package_path = package_path_for(m_config);
	const godot::String package_file = to_godot(package_path);
	const godot::String build_dir = to_godot(m_config.build_path);
	if (godot::FileAccess::file_exists(package_file)) {
		auto package = std::make_shared<am::PackageFileSystem>();
		package->SetPlatformFileSystem<godot::GodotFileSystem>();
		package->SetBasePath(godot::to_os_string(package_file));
		m_impl->file_system = std::move(package);
		m_fs_kind = "package";
		godot::UtilityFunctions::print(godot::String("[Amplitude] using package file system: ") + package_file);
	} else if (godot::DirAccess::dir_exists_absolute(build_dir)) {
		auto loose = std::make_shared<godot::GodotFileSystem>();
		loose->SetBasePath(godot::to_os_string(build_dir));
		m_impl->file_system = std::move(loose);
		m_fs_kind = "loose";
		godot::UtilityFunctions::print(godot::String("[Amplitude] using loose file system: ") + build_dir);
	} else {
		const godot::Error err = fail(godot::ERR_FILE_NOT_FOUND, "locate build path", m_config.build_path);
		shutdown_partial(stage);
		return err;
	}

	if (amEngine == nullptr) {
		const godot::Error err = fail(godot::ERR_CANT_CREATE, "create engine", m_config.build_path);
		shutdown_partial(stage);
		return err;
	}
	amEngine->SetFileSystem(m_impl->file_system);
	amEngine->StartOpenFileSystem();
	stage = Stage::FileSystem;
	if (!poll_until([] { return amEngine->TryFinalizeOpenFileSystem(); })) {
		const godot::Error err = fail(godot::ERR_TIMEOUT, "open file system", m_config.build_path);
		shutdown_partial(stage);
		return err;
	}

	// 5. Built-in extensions (drivers, codecs, nodes, ...).
	if (!am::Engine::RegisterDefaultExtensions()) {
		const godot::Error err = fail(godot::ERR_CANT_CREATE, "register default extensions", "");
		shutdown_partial(stage);
		return err;
	}
	stage = Stage::Extensions;

	// 6. Plugins: the ones linked into this library (the static_plugins build option), then the shared libraries.
	if (!am::Engine::RegisterStaticPlugins()) {
		godot::UtilityFunctions::push_error("[Amplitude] failed to register a static plugin");
	}
#if !defined(AM_PLUGINS_UNSUPPORTED)
	for (const am::AmOsString &path : default_plugin_search_paths()) {
		am::Engine::AddPluginSearchPath(path);
	}
	for (const std::string &path : m_config.plugin_search_paths) {
		am::Engine::AddPluginSearchPath(godot::to_os_string(godot::ProjectSettings::get_singleton()->globalize_path(to_godot(path))));
		if (!godot::OS::get_singleton()->has_feature("editor")) {
			// Exported games: shared objects land next to the executable (or in Contents/Frameworks), not in the PCK folder.
			std::vector<std::string> default_dirs;
			for (const godot::String &dir : exported_default_dirs()) {
				const godot::CharString utf8 = dir.utf8();
				default_dirs.emplace_back(utf8.get_data(), static_cast<size_t>(utf8.length()));
			}
			for (const std::string &exported : exported_plugin_search_dirs(path, default_dirs)) {
				am::Engine::AddPluginSearchPath(godot::to_os_string(to_godot(exported)));
			}
		}
	}
	for (const std::string &name : m_config.plugins) {
		// A missing plugin only limits what it would add, such as a codec: log it and carry on.
		if (am::Engine::LoadPlugin(godot::to_os_string(to_godot(plugin_library_name(name, kDebugBuild)))) == nullptr) {
			godot::UtilityFunctions::push_error(godot::String("[Amplitude] failed to load plugin: ") + to_godot(name));
		}
	}
#endif

	// 7. Engine. Its device opens, and reports it, from here on.
	am::RegisterDeviceNotificationCallback(&on_device_notification);
	if (!amEngine->Initialize(godot::to_os_string(to_godot(m_config.config_file)))) {
		const godot::Error err = fail(godot::ERR_CANT_OPEN, "initialize engine", m_config.config_file);
		shutdown_partial(stage);
		return err;
	}
	stage = Stage::Initialized;

	// 8. Init banks. Their "loaded" notifications are deferred until the engine is running.
	// They are loaded as one batch: the registry starts the SDK's sound file loading once.
	m_starting = true;
	m_deferred_loaded.clear();
	m_banks.begin_batch();
	for (const std::string &bank : m_config.init_banks) {
		if (load_bank_impl(bank) != godot::OK) {
			const godot::Error err = fail(godot::ERR_CANT_OPEN, "load init bank", bank);
			shutdown_partial(stage);
			return err;
		}
	}
	m_banks.end_batch();
	if (!poll_until([this] {
			m_banks.update();
			return !m_banks.has_pending();
		})) {
		const godot::Error err = fail(godot::ERR_TIMEOUT, "load init banks", m_config.build_path);
		shutdown_partial(stage);
		return err;
	}

	// The global entity takes one slot of the entity pool, before any node entity.
	m_impl->global_entity = amEngine->AddEntity(static_cast<am::AmEntityID>(kGlobalEntityId));
	if (!m_impl->global_entity.Valid()) {
		const godot::Error err = fail(godot::ERR_CANT_CREATE, "create global entity (game.entities too small?)", m_config.config_file);
		shutdown_partial(stage);
		return err;
	}

	// 9. Running.
	// Order: engine_started first, then bank_loaded for each init bank.
	// m_starting stays true during the client loop so completions are buffered and flushed in order.
	m_session.fetch_add(1);
	m_running = true;
	// Before the clients: their entities and rooms register with it as they start.
	m_impl->spatial.on_engine_started(m_config);
	const std::vector<Client *> clients = m_clients;
	for (Client *client : clients) {
		// A handler may have freed (and unregistered) a client later in the snapshot.
		if (std::find(m_clients.begin(), m_clients.end(), client) != m_clients.end()) {
			client->on_engine_started();
		}
	}
	if (!m_running) {
		// A client handler stopped the engine during startup; shutdown already cleaned up.
		return godot::OK;
	}
	m_starting = false;
	const std::vector<std::string> loaded = std::move(m_deferred_loaded);
	m_deferred_loaded.clear();
	if (m_on_bank_loaded) {
		for (const std::string &bank : loaded) {
			m_on_bank_loaded(bank);
		}
	}
	return godot::OK;
}

void AmplitudeService::tick(double delta_seconds) {
	if (!m_running) {
		return;
	}
	// Any sub-step may run user handlers (bank_loaded, posted callbacks) that stop the engine:
	// bail out as soon as it is no longer running, since the SDK is gone.
	m_banks.update();
	if (!m_running) {
		return;
	}
	// Hidden node entities follow their node; a freed node cancels the events running on its entity.
	m_impl->node_entities.tick();
	if (!m_running) {
		return;
	}
	// Rooms and environments are applied to the entities before the SDK advances.
	m_impl->spatial.tick(delta_seconds);
	if (!m_running) {
		return;
	}
	// The SDK takes milliseconds.
	amEngine->AdvanceFrame(static_cast<am::AmTime>(delta_seconds * 1000.0));
	if (!m_running) {
		return;
	}
	// Messages logged from the audio thread are queued until the next flush.
	if (m_impl->logger) {
		m_impl->logger->Flush();
	}
	if (!m_running) {
		return;
	}
	// A callback may also restart the engine: the rest of this batch belongs to the session that ended.
	const uint64_t session = m_session.load();
	m_queue.drain([this, session] { return m_running && m_session.load() == session; });
}

void AmplitudeService::shutdown() {
	if (m_shutting_down) {
		return;
	}
	if (!m_running && m_impl->logger == nullptr) {
		return; // nothing was started, or it is already stopped
	}
	m_shutting_down = true;

	if (m_running) {
		m_running = false;
		// Nothing of the spatial runtime may reach the SDK from here on.
		m_impl->spatial.on_engine_stopping();
		remove_global_entity();
		// Reverse registration order: children stop before the ancestors they borrow entities from.
		std::vector<Client *> clients = m_clients;
		std::reverse(clients.begin(), clients.end());
		for (Client *client : clients) {
			if (std::find(m_clients.begin(), m_clients.end(), client) != m_clients.end()) {
				client->on_engine_stopping();
			}
		}
	}
	shutdown_partial(Stage::Initialized);

	m_shutting_down = false;
}

void AmplitudeService::remove_global_entity() {
	// The node entities go with the global one: both need the engine, and no channel can use them afterwards.
	m_impl->node_entities.release_all();
	if (m_impl->global_entity.Valid()) {
		amEngine->RemoveEntity(m_impl->global_entity.GetId());
		m_impl->global_entity.Clear();
	}
}

void AmplitudeService::shutdown_partial(Stage stage) {
	m_running = false;
	m_impl->spatial.on_engine_stopping();
	remove_global_entity();
	m_starting = false;
	m_deferred_loaded.clear();
	// The device is about to close because of us: nobody has to hear about it.
	am::UnregisterDeviceNotificationCallback();
	m_queue.clear();

	const auto reached = [stage](Stage s) { return static_cast<int>(stage) >= static_cast<int>(s); };

	if (reached(Stage::Initialized)) {
		// The SDK's loader threads read the bank map without a lock, and neither UnloadSoundBank
		// nor Deinitialize waits for them: let the in-flight batch finish first. If it does not
		// within the timeout we continue the teardown anyway, which risks a crash in the SDK
		// but is better than hanging the application on exit.
		if (!poll_until([this] { return m_banks.settle(); })) {
			godot::UtilityFunctions::push_error("[Amplitude] shutdown: timed out waiting for bank loading to finish");
		}
		// The SDK queues the start of a played sound for the next frame, and Deinitialize runs one last frame.
		// Run it now, while the sounds are still loaded: after unload_all() it would start sounds whose data is gone.
		amEngine->AdvanceFrame(0.0);
		m_banks.unload_all();
		amEngine->Deinitialize();
	}
	if (reached(Stage::FileSystem)) {
		amEngine->StartCloseFileSystem();
		if (!poll_until([] { return amEngine->TryFinalizeCloseFileSystem(); })) {
			godot::UtilityFunctions::push_error("[Amplitude] shutdown: timed out closing the file system");
		}
	}
	if (reached(Stage::Extensions)) {
		am::Engine::UnregisterDefaultExtensions();
	}
	if (reached(Stage::FileSystem)) {
		am::Engine::DestroyInstance();
	}
	m_impl->file_system.reset();
	m_fs_kind = "none";

	if (reached(Stage::Logger)) {
		am::Logger::SetLogger(nullptr);
		m_impl->logger.reset(); // flushes what is still queued
	}
	if (reached(Stage::Memory)) {
		am::MemoryManager::Deinitialize();
	}
}

} // namespace amplitude_godot
