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

#include "runtime/obstruction_debug_draw.h"

#include <godot_cpp/classes/canvas_item.hpp>
#include <godot_cpp/classes/immediate_mesh.hpp>
#include <godot_cpp/classes/mesh_instance3d.hpp>
#include <godot_cpp/classes/node2d.hpp>
#include <godot_cpp/classes/rendering_server.hpp>
#include <godot_cpp/classes/standard_material3d.hpp>
#include <godot_cpp/variant/color.hpp>

namespace godot {

namespace {
Color ray_color(const amplitude_godot::spatial::RayCast &p_ray) {
	const float amount = Math::clamp(p_ray.amount, 0.0f, 1.0f);
	Color c = Color(0, 1, 0).lerp(Color(1, 0, 0), amount);
	c.a = p_ray.indirect ? 0.5f : 1.0f;
	return c;
}
} // namespace

void ObstructionDebugDraw::release() {
	Object *node = ObjectDB::get_instance(ObjectID(_node_id));
	if (node != nullptr) {
		Node *n = Object::cast_to<Node>(node);
		if (n != nullptr) {
			// Detach the mesh first: freeing a MeshInstance3D that still owns an ImmediateMesh with surfaces makes the
			// dummy (headless) renderer log an error.
			MeshInstance3D *instance = Object::cast_to<MeshInstance3D>(n);
			if (instance != nullptr) {
				Ref<ImmediateMesh> mesh = instance->get_mesh();
				if (mesh.is_valid()) {
					mesh->clear_surfaces();
				}
				instance->set_mesh(Ref<Mesh>());
			}
			if (n->get_parent() != nullptr) {
				// The parent may be busy adding or removing children (the tree is being torn down): defer the removal.
				n->queue_free();
			} else {
				memdelete(n);
			}
		}
	}
	_node_id = 0;
	_viewport_id = 0;
}

void ObstructionDebugDraw::ensure_node(Viewport *p_viewport, bool p_2d) {
	if (ObjectDB::get_instance(ObjectID(_node_id)) != nullptr && _viewport_id == static_cast<uint64_t>(p_viewport->get_instance_id()) && _is_2d == p_2d) {
		return;
	}
	release();
	Node *node = nullptr;
	if (p_2d) {
		Node2D *overlay = memnew(Node2D);
		overlay->set_as_top_level(true);
		overlay->set_z_index(4096);
		node = overlay;
	} else {
		MeshInstance3D *instance = memnew(MeshInstance3D);
		Ref<ImmediateMesh> mesh;
		mesh.instantiate();
		instance->set_mesh(mesh);
		Ref<StandardMaterial3D> material;
		material.instantiate();
		material->set_shading_mode(BaseMaterial3D::SHADING_MODE_UNSHADED);
		material->set_flag(BaseMaterial3D::FLAG_ALBEDO_FROM_VERTEX_COLOR, true);
		material->set_transparency(BaseMaterial3D::TRANSPARENCY_ALPHA);
		instance->set_material_override(material);
		instance->set_as_top_level(true);
		node = instance;
	}
	node->set_name("AmplitudeObstructionDebugDraw");
	p_viewport->add_child(node);
	_node_id = static_cast<uint64_t>(node->get_instance_id());
	_viewport_id = static_cast<uint64_t>(p_viewport->get_instance_id());
	_is_2d = p_2d;
}

void ObstructionDebugDraw::end_frame(Viewport *p_viewport, bool p_2d, float p_units_per_meter) {
	if (p_viewport == nullptr) {
		// No listener: nothing to draw into; clear what is there.
		if (ObjectDB::get_instance(ObjectID(_node_id)) != nullptr) {
			if (_is_2d) {
				draw_2d(p_units_per_meter);
			} else {
				draw_3d(p_units_per_meter);
			}
		}
		return;
	}
	ensure_node(p_viewport, p_2d);
	if (p_2d) {
		draw_2d(p_units_per_meter);
	} else {
		draw_3d(p_units_per_meter);
	}
}

void ObstructionDebugDraw::draw_3d(float p_units_per_meter) {
	MeshInstance3D *instance = Object::cast_to<MeshInstance3D>(ObjectDB::get_instance(ObjectID(_node_id)));
	if (instance == nullptr) {
		return;
	}
	Ref<ImmediateMesh> mesh = instance->get_mesh();
	if (mesh.is_null()) {
		return;
	}
	mesh->clear_surfaces();
	if (_rays.empty()) {
		return;
	}
	mesh->surface_begin(Mesh::PRIMITIVE_LINES);
	for (const amplitude_godot::spatial::RayCast &ray : _rays) {
		const Color color = ray_color(ray);
		mesh->surface_set_color(color);
		mesh->surface_add_vertex(Vector3(ray.from.x, ray.from.y, ray.from.z) * p_units_per_meter);
		mesh->surface_set_color(color);
		mesh->surface_add_vertex(Vector3(ray.to.x, ray.to.y, ray.to.z) * p_units_per_meter);
	}
	mesh->surface_end();
}

void ObstructionDebugDraw::draw_2d(float p_units_per_meter) {
	Node2D *overlay = Object::cast_to<Node2D>(ObjectDB::get_instance(ObjectID(_node_id)));
	if (overlay == nullptr) {
		return;
	}
	RenderingServer *rs = RenderingServer::get_singleton();
	const RID item = overlay->get_canvas_item();
	rs->canvas_item_clear(item);
	for (const amplitude_godot::spatial::RayCast &ray : _rays) {
		rs->canvas_item_add_line(item, Vector2(ray.from.x, ray.from.z) * p_units_per_meter, Vector2(ray.to.x, ray.to.z) * p_units_per_meter, ray_color(ray), 1.0f);
	}
}

} // namespace godot
