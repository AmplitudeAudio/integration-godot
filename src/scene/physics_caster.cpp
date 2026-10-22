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

#include "scene/physics_caster.h"

#include "scene/amplitude_obstruction.h"
#include "spatial/obstruction_math.h"

#include <godot_cpp/classes/canvas_item.hpp>
#include <godot_cpp/classes/collision_object2d.hpp>
#include <godot_cpp/classes/collision_object3d.hpp>
#include <godot_cpp/classes/node3d.hpp>
#include <godot_cpp/classes/physics_direct_space_state2d.hpp>
#include <godot_cpp/classes/physics_direct_space_state3d.hpp>
#include <godot_cpp/classes/physics_material.hpp>
#include <godot_cpp/classes/physics_ray_query_parameters2d.hpp>
#include <godot_cpp/classes/physics_ray_query_parameters3d.hpp>
#include <godot_cpp/classes/rigid_body2d.hpp>
#include <godot_cpp/classes/rigid_body3d.hpp>
#include <godot_cpp/classes/static_body2d.hpp>
#include <godot_cpp/classes/static_body3d.hpp>
#include <godot_cpp/classes/world2d.hpp>
#include <godot_cpp/classes/world3d.hpp>
#include <godot_cpp/variant/array.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/typed_array.hpp>

#include <string>
#include <vector>

namespace godot {

using amplitude_godot::ObstructionConfig;
using amplitude_godot::spatial::ObstructionSurfaces;
using amplitude_godot::spatial::SurfaceFacts;
using amplitude_godot::spatial::Vec3;

namespace {

float scene_scale(float p_upm) {
	return p_upm > 0.0f ? p_upm : 1.0f;
}

// What differs between the 3D and the 2D physics worlds.
struct Traits3D {
	using Vec = Vector3;
	using Node = Node3D;
	using World = World3D;
	using Space = PhysicsDirectSpaceState3D;
	using Params = PhysicsRayQueryParameters3D;
	using Body = CollisionObject3D;

	// The spatial space is the scene space divided by units_per_meter, so this is its inverse.
	static Vec to_scene(const Vec3 &p, float p_scale) { return Vector3(p.x, p.y, p.z) * p_scale; }
	static Ref<World3D> world(const Node *p_node) { return p_node->get_world_3d(); }
	static Space *space(const Ref<World3D> &p_world) { return p_world->get_direct_space_state(); }
	static uint32_t mask(const ObstructionConfig &p_cfg) { return p_cfg.collision_mask; }
	static Ref<PhysicsMaterial> material(const godot::Node *p_collider) {
		if (const auto *body = Object::cast_to<StaticBody3D>(p_collider)) {
			return body->get_physics_material_override();
		}
		if (const auto *body = Object::cast_to<RigidBody3D>(p_collider)) {
			return body->get_physics_material_override();
		}
		return Ref<PhysicsMaterial>();
	}
};

struct Traits2D {
	using Vec = Vector2;
	using Node = CanvasItem;
	using World = World2D;
	using Space = PhysicsDirectSpaceState2D;
	using Params = PhysicsRayQueryParameters2D;
	using Body = CollisionObject2D;

	// The 2D plane is (x, z): the depth axis is dropped.
	static Vec to_scene(const Vec3 &p, float p_scale) { return Vector2(p.x, p.z) * p_scale; }
	static Ref<World2D> world(const Node *p_node) { return p_node->get_world_2d(); }
	static Space *space(const Ref<World2D> &p_world) { return p_world->get_direct_space_state(); }
	static uint32_t mask(const ObstructionConfig &p_cfg) { return p_cfg.collision_mask_2d; }
	static Ref<PhysicsMaterial> material(const godot::Node *p_collider) {
		if (const auto *body = Object::cast_to<StaticBody2D>(p_collider)) {
			return body->get_physics_material_override();
		}
		if (const auto *body = Object::cast_to<RigidBody2D>(p_collider)) {
			return body->get_physics_material_override();
		}
		return Ref<PhysicsMaterial>();
	}
};

// The collision objects a ray must not see on behalf of p_node: the nearest one at or above it (a footstep emitter
// inside the player body, a camera inside a capsule) and every one in its own subtree.
template <class T>
void add_ignored(const godot::Node *p_node, TypedArray<RID> &r_exclude) {
	for (const godot::Node *n = p_node; n != nullptr; n = n->get_parent()) {
		if (const auto *body = Object::cast_to<typename T::Body>(n)) {
			r_exclude.push_back(body->get_rid());
			break;
		}
	}
	std::vector<const godot::Node *> stack{ p_node };
	while (!stack.empty()) {
		const godot::Node *n = stack.back();
		stack.pop_back();
		// The node itself, when it is a body, was added above.
		if (n != p_node) {
			if (const auto *body = Object::cast_to<typename T::Body>(n)) {
				r_exclude.push_back(body->get_rid());
			}
		}
		const int count = n->get_child_count();
		for (int i = 0; i < count; ++i) {
			stack.push_back(n->get_child(i));
		}
	}
}

SurfaceFacts surface_facts(const godot::Node *p_collider, const Ref<PhysicsMaterial> &p_material) {
	SurfaceFacts facts;
	const int count = p_collider->get_child_count();
	for (int i = 0; i < count; ++i) {
		if (const auto *override_node = Object::cast_to<AmplitudeObstruction>(p_collider->get_child(i))) {
			facts.override_amount = override_node->get_amount();
			break;
		}
	}
	if (p_material.is_valid()) {
		facts.material_path = std::string(p_material->get_path().utf8().get_data());
	}
	const Array groups = p_collider->get_groups();
	for (int i = 0; i < groups.size(); ++i) {
		const String group = groups[i];
		// Engine-internal groups (e.g. "_physics_process_internal") are not surface names.
		if (!group.begins_with("_")) {
			facts.groups.emplace_back(group.utf8().get_data());
		}
	}
	return facts;
}

template <class T>
float cast_in_world(const godot::Node *p_source, const godot::Node *p_listener, const Ref<typename T::World> &p_world,
		const Vec3 &p_from, const Vec3 &p_to, uint32_t p_mask, const ObstructionConfig &p_cfg, const ObstructionSurfaces &p_surfaces, float p_upm) {
	typename T::Space *space = T::space(p_world);
	if (space == nullptr) {
		return -1.0f;
	}
	const float scale = scene_scale(p_upm);
	const typename T::Vec from = T::to_scene(p_from, scale);
	typename T::Vec to = T::to_scene(p_to, scale);

	const float length = (to - from).length() / scale;
	if (length < 0.01f) {
		return 0.0f;
	}
	const float max_distance = p_cfg.occlusion.max_distance;
	if (length > max_distance) {
		to = from + (to - from) * (max_distance / length);
	}

	TypedArray<RID> exclude;
	add_ignored<T>(p_source, exclude);
	add_ignored<T>(p_listener, exclude);

	Ref<typename T::Params> params = T::Params::create(from, to, p_mask, exclude);
	params->set_collide_with_areas(false);
	params->set_collide_with_bodies(true);
	params->set_hit_from_inside(false);

	// intersect_ray reports only the first hit: re-cast from the same origin with every collider already seen
	// excluded, to collect what lies behind it.
	std::vector<float> amounts;
	for (int i = 0; i < PhysicsCaster::kMaxHitsPerRay; ++i) {
		const Dictionary hit = space->intersect_ray(params);
		if (hit.is_empty()) {
			break;
		}
		const typename T::Vec position = hit["position"];
		const float distance = (position - from).length() / scale;
		float amount = 1.0f;
		if (const auto *collider = Object::cast_to<godot::Node>(static_cast<Object *>(hit["collider"]))) {
			amount = p_surfaces.resolve(surface_facts(collider, T::material(collider)));
		} else {
			amount = p_surfaces.resolve(SurfaceFacts{});
		}
		amounts.push_back(amount * amplitude_godot::spatial::distance_scale(distance, p_cfg.occlusion.full_obstruction_distance, max_distance));
		exclude.push_back(hit["rid"]);
		params->set_exclude(exclude);
	}
	return amplitude_godot::spatial::combine_transmission(amounts);
}

} // namespace

float PhysicsCaster::cast(NodeOcclusionSource &src, const Vec3 &from, const Vec3 &to, godot::Node *listener,
		const ObstructionConfig &cfg, const ObstructionSurfaces &surfaces, float upm) const {
	const godot::Node *source = src.occlusion_node();
	if (source == nullptr || listener == nullptr || !source->is_inside_tree() || !listener->is_inside_tree()) {
		return -1.0f;
	}
	if (const auto *s3 = Object::cast_to<Node3D>(source)) {
		const auto *l3 = Object::cast_to<Node3D>(listener);
		if (l3 == nullptr) {
			return -1.0f;
		}
		const Ref<World3D> world = s3->get_world_3d();
		if (world.is_null() || world != l3->get_world_3d()) {
			return -1.0f;
		}
		return cast_in_world<Traits3D>(source, listener, world, from, to, Traits3D::mask(cfg) & src.obstruction_mask(), cfg, surfaces, upm);
	}
	if (const auto *s2 = Object::cast_to<CanvasItem>(source)) {
		const auto *l2 = Object::cast_to<CanvasItem>(listener);
		if (l2 == nullptr) {
			return -1.0f;
		}
		const Ref<World2D> world = s2->get_world_2d();
		if (world.is_null() || world != l2->get_world_2d()) {
			return -1.0f;
		}
		return cast_in_world<Traits2D>(source, listener, world, from, to, Traits2D::mask(cfg) & src.obstruction_mask(), cfg, surfaces, upm);
	}
	return -1.0f;
}

} // namespace godot
