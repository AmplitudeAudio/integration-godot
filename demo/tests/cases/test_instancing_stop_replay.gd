extends RefCounted

var reason := ""
const H = preload("res://tests/support_instancing.gd")


func run(tree) -> bool:
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false
	var listener := H.listener(tree)
	var emitter := H.emitter(AmplitudeEmitter3D.INSTANCE_MODE_BLENDED, AmplitudeEmitter3D.PLAY_ON_READY)
	var a := H.instance()
	var b := H.instance()
	emitter.add_child(a)
	emitter.add_child(b)
	tree.root.add_child(emitter)
	await H.frames(tree, 3)
	if emitter.get_bound_instance_count() != 2:
		reason = "expected 2 bound before the stop"
		return false
	emitter.stop()
	await H.frames(tree, 4)
	if emitter.get_bound_instance_count() != 0 or a.is_bound() or b.is_bound():
		reason = "stop() left instances bound (%d)" % emitter.get_bound_instance_count()
		return false
	emitter.play()
	await H.frames(tree, 3)
	if emitter.get_bound_instance_count() != 2 or not a.is_bound() or not b.is_bound():
		reason = "play() did not rebind (%d)" % emitter.get_bound_instance_count()
		return false
	# A restart over a playing sound drops the old channel silently: no instance may stay bound to it twice.
	emitter.play()
	await H.frames(tree, 3)
	if emitter.get_bound_instance_count() != 2:
		reason = "a restart over a playing sound gave %d bound" % emitter.get_bound_instance_count()
		return false
	emitter.free()
	listener.free()
	await H.frames(tree, 2)
	return true
