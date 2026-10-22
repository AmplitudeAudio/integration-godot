extends RefCounted

var reason := ""
const H = preload("res://tests/support_obstruction.gd")


func run(tree) -> bool:
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false
	var listener := H.listener_3d(tree)
	# An entity with no voice is a source but never active.
	var entity := AmplitudeEntity3D.new()
	entity.obstruction_mode = AmplitudeEntity3D.OBSTRUCTION_MODE_SINGLE_RAY
	tree.root.add_child(entity)
	entity.global_position = Vector3(0, 0, -10)
	# A stopped emitter.
	var emitter := H.emitter_3d(tree, Vector3(0, 0, -8), AmplitudeEmitter3D.OBSTRUCTION_MODE_SINGLE_RAY)
	emitter.stop(0.0)
	var wall := H.wall_3d(tree, Vector3(0, 0, -5), Vector3(10, 10, 0.5))
	await H.physics_then_process(tree, 2, 10)
	for i in 10:
		await tree.process_frame
		var rays := int(Amplitude._get_spatial_stats_for_tests().rays_last_tick)
		if rays != 0:
			reason = "a silent source spent %d rays" % rays
			return false
	if int(Amplitude._get_spatial_stats_for_tests().sources) < 1:
		reason = "the silent entity is not a registered source"
		return false
	entity.free()
	emitter.free()
	wall.free()
	listener.free()
	await H.frames(tree, 2)
	return true
