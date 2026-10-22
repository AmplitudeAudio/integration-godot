extends RefCounted

var reason := ""
const H = preload("res://tests/support_obstruction.gd")


func run(tree) -> bool:
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false
	await tree.process_frame
	var listener := H.listener_3d(tree)
	# The emitter lives in a SubViewport with its own World3D: it cannot be cast against the listener.
	var viewport := SubViewport.new()
	viewport.own_world_3d = true
	tree.root.add_child(viewport)
	var emitter := H.emitter_3d(tree, Vector3(0, 0, -10), AmplitudeEmitter3D.OBSTRUCTION_MODE_SINGLE_RAY, viewport)
	await H.physics_then_process(tree, 2, 5)
	for i in 20:
		await tree.process_frame
		var rays := int(Amplitude._get_spatial_stats_for_tests().rays_last_tick)
		if rays != 0:
			reason = "a source in another world spent %d rays" % rays
			return false
	if int(Amplitude._get_spatial_stats_for_tests().sources) < 1 or H.obstruction(emitter) != 0.0:
		reason = "the other-world emitter is not a source, or got an obstruction"
		return false
	viewport.free()
	listener.free()
	await H.frames(tree, 2)
	return true
