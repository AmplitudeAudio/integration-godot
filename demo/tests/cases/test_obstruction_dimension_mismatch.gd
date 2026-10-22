extends RefCounted

var reason := ""
const H = preload("res://tests/support_obstruction.gd")


func run(tree) -> bool:
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false
	var listener := H.listener_3d(tree)
	var emitter := AmplitudeEmitter2D.new()
	var s := AmplitudeSoundObjectRef.new()
	s.id = H.LOOP_ENTITY
	emitter.sound = s
	emitter.obstruction_mode = AmplitudeEmitter2D.OBSTRUCTION_MODE_SINGLE_RAY
	tree.root.add_child(emitter)
	emitter.global_position = Vector2(0, -10)
	await H.physics_then_process(tree, 2, 5)
	for i in 20:
		await tree.process_frame
		var rays := int(Amplitude._get_spatial_stats_for_tests().rays_last_tick)
		if rays != 0:
			reason = "a 2D source with a 3D listener spent %d rays" % rays
			return false
	if int(Amplitude._get_spatial_stats_for_tests().sources) < 1:
		reason = "the 2D emitter is not a source"
		return false
	if H.obstruction(emitter) != 0.0:
		reason = "a mismatched source got obstruction %s" % H.obstruction(emitter)
		return false
	emitter.free()
	listener.free()
	await H.frames(tree, 2)
	return true
