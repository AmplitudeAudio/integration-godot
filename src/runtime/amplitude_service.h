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
#include "runtime/bank_registry.h"
#include "runtime/main_thread_queue.h"
#include "types/callback_state.h"

#include <godot_cpp/classes/global_constants.hpp>

#include <atomic>
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace SparkyStudios::Audio::Amplitude {
class Entity;
}

namespace godot {
class NodeEntityRegistry;
class SpatialRuntime;
}

namespace amplitude_godot {

/// Owns the Amplitude engine lifecycle: memory, logger, file system, plugins, banks, frame tick.
/// It is the only code that sets up and tears down the engine. Main-thread only, except post().
class AmplitudeService {
public:
	/// Receives engine lifecycle notifications.
	struct Client {
		virtual void on_engine_started() = 0;
		virtual void on_engine_stopping() = 0;
		virtual ~Client() = default;
	};

	using BankListener = std::function<void(const std::string &file)>;
	/// `notification` is an SDK eDeviceNotification.
	using DeviceListener = std::function<void(int notification, const std::string &device_name)>;

	static AmplitudeService &get();

	/// Starts the engine. Returns OK, or ERR_FILE_NOT_FOUND (build path), ERR_TIMEOUT (file system
	/// or banks), ERR_CANT_OPEN (config or banks) or ERR_CANT_CREATE (engine instance).
	/// On failure everything done so far is rolled back. ERR_ALREADY_IN_USE if already running.
	godot::Error startup(const AmplitudeConfig &cfg);

	/// Advances the engine by delta_seconds. Does nothing when the engine is not running.
	void tick(double delta_seconds);

	/// Stops the engine. Idempotent; safe after a failed startup.
	void shutdown();

	bool is_running() const;
	/// True while shutdown() notifies the clients (is_running() is already false then).
	bool is_shutting_down() const { return m_shutting_down; }
	BankRegistry &banks();
	void post(std::function<void()> fn);

	/// Increments on every successful startup. Handles remember the session they were created in;
	/// when it differs (or the engine is not running) they are invalid.
	uint64_t session() const;

	/// Registry of the callback states that SDK callbacks may target (see CallbackState).
	CallbackRegistry &callbacks();

	/// Called from SDK callbacks on any thread: forwards `event_code` to the state registered under
	/// `token` on the main thread. Dropped when the state is gone, the engine is not running, or the
	/// state belongs to an older session.
	void post_callback(uint64_t token, int event_code);

	/// Called from the SDK's device callback on any thread: forwards the change to the device listener.
	void post_device_change(int notification, const std::string &device_name);

	/// Calls on_engine_started() right away if the engine is already running.
	void register_client(Client *client);
	void unregister_client(Client *client);

	/// Loads (or adds a reference to) a bank. The "loaded" listener fires when it is ready.
	godot::Error load_bank(const std::string &file);
	/// Drops one reference. The "unloaded" listener fires when the bank is actually unloaded.
	void unload_bank(const std::string &file);
	/// Listeners for bank events; used by the Amplitude singleton to emit its signals.
	void set_bank_listeners(BankListener loaded, BankListener unloaded);

	/// Listener for the state changes of the output device, called on the main thread while the engine runs. The changes
	/// of the engine's own start are delivered on its first tick. Used by the Amplitude singleton.
	void set_device_listener(DeviceListener listener);

	const AmplitudeConfig &config() const;

	/// The entity used for sounds with no spatial owner (id kGlobalEntityId). Valid only while the
	/// engine is running.
	const SparkyStudios::Audio::Amplitude::Entity &global_entity() const;

	/// Hidden per-node entities for Amplitude.play_on (see NodeEntityRegistry). Ticked with the service and emptied
	/// when the engine stops.
	godot::NodeEntityRegistry &node_entities();

	/// Rooms, environments and the targets they are applied to. Ticked with the service and emptied when the engine
	/// stops. Always safe to call; its registries are empty while the engine is not running.
	godot::SpatialRuntime &spatial();

	/// Id of the global entity. 0 is the SDK's invalid object id, so the maximum value is free for it.
	static constexpr uint64_t kGlobalEntityId = UINT64_MAX;

	/// "package", "loose" or "none" (engine not running).
	const char *file_system_kind() const;

private:
	AmplitudeService();
	~AmplitudeService();
	AmplitudeService(const AmplitudeService &) = delete;
	AmplitudeService &operator=(const AmplitudeService &) = delete;

	/// Startup progress; teardown undoes every stage reached, in reverse order.
	enum class Stage {
		None,
		Memory,
		Logger,
		FileSystem, // engine instance created, file system set and opening started
		Extensions,
		Initialized, // engine initialized
	};

	struct Impl;

	godot::Error load_bank_impl(const std::string &file);
	godot::Error fail(godot::Error err, const char *step, const std::string &path);
	void shutdown_partial(Stage stage);
	void remove_global_entity();
	bool poll_until(const std::function<bool()> &done) const;

	std::unique_ptr<Impl> m_impl;
	MainThreadQueue m_queue;
	CallbackRegistry m_callbacks;
	std::atomic<uint64_t> m_session{ 0 };
	BankRegistry m_banks;
	std::vector<Client *> m_clients;
	AmplitudeConfig m_config;
	BankListener m_on_bank_loaded;
	BankListener m_on_bank_unloaded;
	DeviceListener m_on_device_changed;
	const char *m_fs_kind = "none";
	std::vector<std::string> m_deferred_loaded;
	bool m_starting = false;
	bool m_running = false;
	bool m_shutting_down = false;
};

} // namespace amplitude_godot
