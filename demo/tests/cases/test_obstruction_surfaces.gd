extends RefCounted

var reason := ""
const H = preload("res://tests/support_obstruction.gd")
const MATERIAL_PATH := "res://tests/obstruction_material.tres"


func _settle(tree, emitter) -> float:
	await H.physics_then_process(tree, 2, 12)
	return H.obstruction(emitter)


func run(tree) -> bool:
	ProjectSettings.set_setting("amplitude_audio/obstruction/attack_time", 0.0)
	ProjectSettings.set_setting("amplitude_audio/obstruction/release_time", 0.0)
	ProjectSettings.set_setting("amplitude_audio/obstruction/material_amounts", {MATERIAL_PATH: 0.5})
	ProjectSettings.set_setting("amplitude_audio/obstruction/group_amounts", {"surface.wood": 0.2})
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false
	var listener := H.listener_3d(tree)
	var emitter := H.emitter_3d(tree, Vector3(0, 0, -10), AmplitudeEmitter3D.OBSTRUCTION_MODE_SINGLE_RAY)

	var wall := H.wall_3d(tree, Vector3(0, 0, -5), Vector3(10, 10, 0.5))
	var override := AmplitudeObstruction.new()
	override.amount = 0.3
	wall.add_child(override)
	var v: float = await _settle(tree, emitter)
	if absf(v - 0.3) > 0.02:
		reason = "AmplitudeObstruction child: %s, expected 0.3" % v
		return false
	wall.free()

	wall = H.wall_3d(tree, Vector3(0, 0, -5), Vector3(10, 10, 0.5))
	var material := PhysicsMaterial.new()
	material.resource_path = MATERIAL_PATH
	wall.physics_material_override = material
	v = await _settle(tree, emitter)
	if absf(v - 0.5) > 0.02:
		reason = "physics material: %s, expected 0.5" % v
		return false
	wall.free()

	wall = H.wall_3d(tree, Vector3(0, 0, -5), Vector3(10, 10, 0.5))
	wall.add_to_group("surface.wood.thin")
	v = await _settle(tree, emitter)
	if absf(v - 0.2) > 0.02:
		reason = "group surface.wood.thin: %s, expected 0.2" % v
		return false
	wall.free()

	# Two walls on one ray: the re-cast finds the second one, and the amounts combine as 1 - (1 - a)(1 - b).
	wall = H.wall_3d(tree, Vector3(0, 0, -5), Vector3(10, 10, 0.5))
	var first := AmplitudeObstruction.new()
	first.amount = 0.3
	wall.add_child(first)
	var behind := H.wall_3d(tree, Vector3(0, 0, -7), Vector3(10, 10, 0.5))
	var second := AmplitudeObstruction.new()
	second.amount = 0.5
	behind.add_child(second)
	v = await _settle(tree, emitter)
	if absf(v - 0.65) > 0.02:
		reason = "two walls (0.3 and 0.5): %s, expected 0.65" % v
		return false
	wall.free()
	behind.free()

	wall = H.wall_3d(tree, Vector3(0, 0, -5), Vector3(10, 10, 0.5))
	v = await _settle(tree, emitter)
	if absf(v - 1.0) > 0.02:
		reason = "default amount: %s, expected 1.0" % v
		return false
	wall.free()
	emitter.free()
	listener.free()
	await H.frames(tree, 2)
	return true
