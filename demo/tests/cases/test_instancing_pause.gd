extends RefCounted

var reason := ""
const H = preload("res://tests/support_instancing.gd")


func run(tree) -> bool:
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false
	var listener := H.listener(tree)
	var emitter := H.emitter(AmplitudeEmitter3D.INSTANCE_MODE_BLENDED, AmplitudeEmitter3D.PLAY_ON_READY)
	emitter.add_child(H.instance())
	emitter.add_child(H.instance())
	tree.root.add_child(emitter)
	await H.frames(tree, 3)
	emitter.pause()
	await H.frames(tree, 3)
	if emitter.get_bound_instance_count() != 2:
		reason = "pause dropped the instances (%d)" % emitter.get_bound_instance_count()
		return false
	emitter.resume()
	await H.frames(tree, 3)
	if emitter.get_bound_instance_count() != 2:
		reason = "resume changed the instances (%d)" % emitter.get_bound_instance_count()
		return false
	emitter.free()
	listener.free()
	await H.frames(tree, 2)
	return true
