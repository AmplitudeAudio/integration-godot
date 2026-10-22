extends RefCounted

var reason := ""
const H = preload("res://tests/support_obstruction.gd")


func run(tree) -> bool:
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false
	var listener := H.listener_3d(tree)
	var emitter := H.emitter_3d(tree, Vector3(0, 0, -10), AmplitudeEmitter3D.OBSTRUCTION_MODE_SINGLE_RAY)
	var wall := H.wall_3d(tree, Vector3(0, 0, -5), Vector3(10, 10, 0.5))
	await H.physics_then_process(tree, 2, 20)
	if H.obstruction(emitter) <= 0.0 or H.occlusion(emitter) != 0.0:
		reason = "behind a wall: obstruction %s (want > 0), occlusion %s (want 0)" % [H.obstruction(emitter), H.occlusion(emitter)]
		return false
	wall.free()
	await H.physics_then_process(tree, 2, 1)
	# 2 seconds at the 60 Hz of the headless runner.
	var frames := 0
	while H.obstruction(emitter) >= 0.05 and frames < 120:
		await tree.process_frame
		frames += 1
	if H.obstruction(emitter) >= 0.05:
		reason = "the obstruction did not decay after the wall was removed (%s)" % H.obstruction(emitter)
		return false
	emitter.free()
	listener.free()
	await H.frames(tree, 2)
	return true
