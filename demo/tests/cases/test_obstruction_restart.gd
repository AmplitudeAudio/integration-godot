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
	if H.obstruction(emitter) <= 0.0:
		reason = "no obstruction before the restart"
		return false
	Amplitude.stop()
	if H.obstruction(emitter) != 0.0 or int(Amplitude._get_spatial_stats_for_tests().sources) != 0:
		reason = "values or sources survived the stop"
		return false
	if Amplitude.start() != OK:
		reason = "restart failed"
		return false
	if H.obstruction(emitter) != 0.0:
		reason = "the obstruction did not start from 0 after the restart (%s)" % H.obstruction(emitter)
		return false
	await H.physics_then_process(tree, 2, 30)
	if H.obstruction(emitter) <= 0.0:
		reason = "the obstruction did not come back after the restart"
		return false
	emitter.free()
	wall.free()
	listener.free()
	await H.frames(tree, 2)
	return true
