extends RefCounted

var reason := ""
const H = preload("res://tests/support_obstruction.gd")


func run(tree) -> bool:
	ProjectSettings.set_setting("amplitude_audio/obstruction/attack_time", 0.0)
	ProjectSettings.set_setting("amplitude_audio/obstruction/release_time", 0.0)
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false
	var listener := H.listener_3d(tree)
	var center := Vector3(0, 0, -10)
	var emitter := H.emitter_3d(tree, center, AmplitudeEmitter3D.OBSTRUCTION_MODE_MULTIPLE_RAYS)
	var walls: Array = []
	# A closed box of 6 walls around the emitter.
	for axis in 3:
		for sign in [-1.0, 1.0]:
			var offset := Vector3.ZERO
			offset[axis] = 2.25 * sign
			var size := Vector3(5, 5, 5)
			size[axis] = 0.5
			walls.append(H.wall_3d(tree, center + offset, size))
	await H.physics_then_process(tree, 2, 40)
	if H.occlusion(emitter) <= 0.0 or H.obstruction(emitter) != 0.0:
		reason = "enclosed: occlusion %s (want > 0), obstruction %s (want 0)" % [H.occlusion(emitter), H.obstruction(emitter)]
		return false
	for w in walls:
		w.free()
	emitter.free()
	listener.free()
	await H.frames(tree, 2)
	return true
