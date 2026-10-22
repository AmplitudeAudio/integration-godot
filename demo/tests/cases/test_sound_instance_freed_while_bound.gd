extends RefCounted

var reason := ""
const H = preload("res://tests/support_instancing.gd")


func run(tree) -> bool:
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false
	var listener := H.listener(tree)
	var emitter := H.emitter(AmplitudeEmitter3D.INSTANCE_MODE_SEPARATE, AmplitudeEmitter3D.PLAY_ON_READY)
	var a := H.instance(Vector3(5, 0, 0))
	var b := H.instance(Vector3(-5, 0, 0))
	a.obstruction_mode = AmplitudeSoundInstance3D.OBSTRUCTION_MODE_SINGLE_RAY
	b.obstruction_mode = AmplitudeSoundInstance3D.OBSTRUCTION_MODE_SINGLE_RAY
	emitter.add_child(a)
	emitter.add_child(b)
	tree.root.add_child(emitter)
	await tree.physics_frame
	await tree.physics_frame
	await H.frames(tree, 4)
	var before: Dictionary = Amplitude._get_spatial_stats_for_tests()
	if emitter.get_bound_instance_count() != 2 or before.sources < 2 or before.targets < 2:
		reason = "setup: bound %d, stats %s" % [emitter.get_bound_instance_count(), before]
		return false
	# Freed in the middle of a frame, while the spatial and occlusion processors run.
	tree.process_frame.connect(func(): a.free(), CONNECT_ONE_SHOT)
	await H.frames(tree, 2)
	var after: Dictionary = Amplitude._get_spatial_stats_for_tests()
	if after.sources != before.sources - 1 or after.targets != before.targets - 1:
		reason = "freed instance still registered: before %s after %s" % [before, after]
		return false
	await H.frames(tree, 3)
	if emitter.get_bound_instance_count() != 1 or not b.is_bound():
		reason = "the surviving instance is wrong (%d bound)" % emitter.get_bound_instance_count()
		return false
	# Freed in the same frame as the emitter.
	emitter.free()
	b.free() if is_instance_valid(b) else null
	await H.frames(tree, 3)
	var end: Dictionary = Amplitude._get_spatial_stats_for_tests()
	if end.sources != before.sources - 2:
		reason = "sources left after freeing everything: %s" % [end]
		return false
	listener.free()
	return true
