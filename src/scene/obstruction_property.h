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

#include <godot_cpp/core/class_db.hpp>

#include <cstdint>

// The obstruction_mode / obstruction_mask properties shared by every entity-owning node (entity, emitter, event).
// A class declares AMPLITUDE_OBSTRUCTION_ENUM in a public section before its members, AMPLITUDE_OBSTRUCTION_MEMBERS
// in a private one and AMPLITUDE_OBSTRUCTION_ACCESSORS in a public one, defines apply_obstruction() itself, then
// uses AMPLITUDE_OBSTRUCTION_DEFINE and AMPLITUDE_OBSTRUCTION_BIND in its .cpp and VARIANT_ENUM_CAST in its header.

#define AMPLITUDE_OBSTRUCTION_ENUM \
	enum ObstructionMode { \
		OBSTRUCTION_MODE_NONE, \
		OBSTRUCTION_MODE_SINGLE_RAY, \
		OBSTRUCTION_MODE_MULTIPLE_RAYS, \
	};

#define AMPLITUDE_OBSTRUCTION_MEMBERS \
	ObstructionMode _obstruction_mode = OBSTRUCTION_MODE_NONE; \
	uint32_t _obstruction_mask = 0xFFFFFFFF; \
	/* Pushes mode and mask to the entity this node owns. */ \
	void apply_obstruction();

#define AMPLITUDE_OBSTRUCTION_ACCESSORS \
	void set_obstruction_mode(ObstructionMode mode); \
	ObstructionMode get_obstruction_mode() const; \
	void set_obstruction_mask(int64_t mask); \
	int64_t get_obstruction_mask() const;

#define AMPLITUDE_OBSTRUCTION_DEFINE(Class) \
	void Class::set_obstruction_mode(ObstructionMode mode) { \
		_obstruction_mode = mode; \
		apply_obstruction(); \
	} \
	Class::ObstructionMode Class::get_obstruction_mode() const { \
		return _obstruction_mode; \
	} \
	void Class::set_obstruction_mask(int64_t mask) { \
		_obstruction_mask = static_cast<uint32_t>(mask); \
		apply_obstruction(); \
	} \
	int64_t Class::get_obstruction_mask() const { \
		return static_cast<int64_t>(_obstruction_mask); \
	}

// p_layers_hint is PROPERTY_HINT_LAYERS_3D_PHYSICS or PROPERTY_HINT_LAYERS_2D_PHYSICS.
#define AMPLITUDE_OBSTRUCTION_BIND(Class, p_layers_hint) \
	ClassDB::bind_method(D_METHOD("set_obstruction_mode", "mode"), &Class::set_obstruction_mode); \
	ClassDB::bind_method(D_METHOD("get_obstruction_mode"), &Class::get_obstruction_mode); \
	ADD_PROPERTY(PropertyInfo(Variant::INT, "obstruction_mode", PROPERTY_HINT_ENUM, "None,Single Ray,Multiple Rays"), "set_obstruction_mode", "get_obstruction_mode"); \
	ClassDB::bind_method(D_METHOD("set_obstruction_mask", "mask"), &Class::set_obstruction_mask); \
	ClassDB::bind_method(D_METHOD("get_obstruction_mask"), &Class::get_obstruction_mask); \
	ADD_PROPERTY(PropertyInfo(Variant::INT, "obstruction_mask", p_layers_hint), "set_obstruction_mask", "get_obstruction_mask"); \
	BIND_ENUM_CONSTANT(OBSTRUCTION_MODE_NONE); \
	BIND_ENUM_CONSTANT(OBSTRUCTION_MODE_SINGLE_RAY); \
	BIND_ENUM_CONSTANT(OBSTRUCTION_MODE_MULTIPLE_RAYS);
