extends RefCounted

var reason := ""
const H = preload("res://tests/support_obstruction.gd")


func _orphan_obstruction() -> float:
	var states: Array = Amplitude._get_orphan_spatial_states_for_tests()
	if states.is_empty():
		return -1.0
	return float(states[0].obstruction)


func _release_time() -> float:
	return float(ProjectSettings.get_setting("amplitude_audio/obstruction/release_time", 0.25))


# Waits until the obstruction drops under 0.05. Returns the last value read.
# From 1.0 that takes three release times; a busy machine, with its irregular frames, gets two more seconds.
func _decay(tree, read: Callable) -> float:
	var deadline := Time.get_ticks_msec() + int((_release_time() * 3.0 + 2.0) * 1000.0)
	var value: float = read.call()
	while value >= 0.05 and Time.get_ticks_msec() < deadline:
		await tree.process_frame
		value = read.call()
	return value


func run(tree) -> bool:
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false
	var listener := H.listener_3d(tree)
	var wall := H.wall_3d(tree, Vector3(0, 0, -5), Vector3(10, 10, 0.5))

	# 1. Freeing a playing, obstructed emitter hands its entity to an orphan record that smooths down.
	var emitter := H.emitter_3d(tree, Vector3(0, 0, -10), AmplitudeEmitter3D.OBSTRUCTION_MODE_SINGLE_RAY)
	emitter.stop_on = AmplitudeEmitter3D.STOP_ON_NONE
	await H.physics_then_process(tree, 2, 30)
	if H.obstruction(emitter) <= 0.3:
		reason = "the emitter is not obstructed (%s)" % H.obstruction(emitter)
		return false
	emitter.free()
	await tree.process_frame
	var first := _orphan_obstruction()
	if first <= 0.0:
		reason = "the orphan's obstruction snapped to %s on the first frame (expected smoothing)" % first
		return false
	var left := await _decay(tree, _orphan_obstruction)
	if left >= 0.05 or left < 0.0:
		reason = "the orphan's obstruction did not decay under 0.05 (%s)" % left
		return false

	# 2. Switching the mode to None smooths down as well.
	var switched := H.emitter_3d(tree, Vector3(0, 0, -10), AmplitudeEmitter3D.OBSTRUCTION_MODE_SINGLE_RAY)
	await H.physics_then_process(tree, 2, 30)
	if H.obstruction(switched) <= 0.3:
		reason = "the second emitter is not obstructed (%s)" % H.obstruction(switched)
		return false
	switched.obstruction_mode = AmplitudeEmitter3D.OBSTRUCTION_MODE_NONE
	await tree.process_frame
	if H.obstruction(switched) <= 0.0:
		reason = "the obstruction snapped to 0 on the switch to None"
		return false
	var read := func() -> float: return H.obstruction(switched)
	left = await _decay(tree, read)
	if left >= 0.05:
		reason = "the obstruction did not decay after the switch to None (%s)" % left
		return false

	switched.free()
	wall.free()
	listener.free()
	await H.frames(tree, 2)
	return true
