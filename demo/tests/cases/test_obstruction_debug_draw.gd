extends RefCounted

var reason := ""
const H = preload("res://tests/support_obstruction.gd")
const NODE_NAME := "AmplitudeObstructionDebugDraw"


func _find_mesh(tree) -> MeshInstance3D:
	return tree.root.get_node_or_null(NODE_NAME) as MeshInstance3D


func _has_surfaces(tree, frames: int) -> bool:
	for i in frames:
		await tree.process_frame
		var m := _find_mesh(tree)
		if m != null and (m.mesh as ImmediateMesh).get_surface_count() > 0:
			return true
	return false


func run(tree) -> bool:
	# State 1: debug draw on.
	ProjectSettings.set_setting("amplitude_audio/obstruction/debug_draw", true)
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false
	var listener := H.listener_3d(tree)
	var emitter := H.emitter_3d(tree, Vector3(0, 0, -10), AmplitudeEmitter3D.OBSTRUCTION_MODE_MULTIPLE_RAYS)
	var wall := H.wall_3d(tree, Vector3(0, 0, -5), Vector3(5, 5, 0.5))
	await H.physics_then_process(tree, 2, 3)
	if _find_mesh(tree) == null:
		reason = "debug_draw on: no MeshInstance3D in the listener's viewport"
		return false
	if not await _has_surfaces(tree, 40):
		reason = "debug_draw on: the ImmediateMesh never got a surface"
		return false
	Amplitude.stop()
	# The node is released with queue_free(), so it is gone after one frame.
	await tree.process_frame
	if _find_mesh(tree) != null:
		reason = "debug draw node survived the engine stop"
		return false

	# State 2: debug draw off.
	ProjectSettings.set_setting("amplitude_audio/obstruction/debug_draw", false)
	if Amplitude.start() != OK:
		reason = "second start() failed"
		return false
	await H.physics_then_process(tree, 2, 20)
	if _find_mesh(tree) != null:
		reason = "debug_draw off: a debug node exists"
		return false
	Amplitude.stop()
	ProjectSettings.set_setting("amplitude_audio/obstruction/debug_draw", false)
	wall.free()
	emitter.free()
	listener.free()
	await H.frames(tree, 2)
	return true
