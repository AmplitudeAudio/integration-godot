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

#include "runtime/amplitude_service.h"

#include <godot_cpp/classes/node2d.hpp>
#include <godot_cpp/classes/node3d.hpp>

#include <SparkyStudios/Audio/Amplitude/Amplitude.h>

namespace godot {

class AmplitudeListener2D : public Node2D, public amplitude_godot::AmplitudeService::Client {
	GDCLASS(AmplitudeListener2D, Node2D);

private:
	bool _is_default = false;
	float _directivity = 1.0f;
	float _sharpness = 1.0f;
	bool _registered = false;
	SparkyStudios::Audio::Amplitude::Listener _listener;

	void apply_default();
	void clear_default();

protected:
	static void _bind_methods();

public:
	virtual void _enter_tree() override;
	virtual void _exit_tree() override;
	virtual void _process(double delta) override;

	void on_engine_started() override;
	void on_engine_stopping() override;

	void set_is_default(bool is_default);
	bool is_default() const;

	void set_directivity(float directivity);
	float get_directivity() const;

	void set_sharpness(float sharpness);
	float get_sharpness() const;
};

class AmplitudeListener3D : public Node3D, public amplitude_godot::AmplitudeService::Client {
	GDCLASS(AmplitudeListener3D, Node3D);

private:
	bool _is_default = false;
	float _directivity = 1.0f;
	float _sharpness = 1.0f;
	bool _registered = false;
	SparkyStudios::Audio::Amplitude::Listener _listener;

	void apply_default();
	void clear_default();

protected:
	static void _bind_methods();

public:
	virtual void _enter_tree() override;
	virtual void _exit_tree() override;
	virtual void _process(double delta) override;

	void on_engine_started() override;
	void on_engine_stopping() override;

	void set_is_default(bool is_default);
	bool is_default() const;

	void set_directivity(float directivity);
	float get_directivity() const;

	void set_sharpness(float sharpness);
	float get_sharpness() const;
};
} // namespace godot
