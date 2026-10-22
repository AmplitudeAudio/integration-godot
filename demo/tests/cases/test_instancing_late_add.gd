extends RefCounted

var reason := ""
const H = preload("res://tests/support_instancing.gd")


func run(tree) -> bool:
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false
	var listener := H.listener(tree)
	var emitter := H.emitter(AmplitudeEmitter3D.INSTANCE_MODE_BLENDED, AmplitudeEmitter3D.PLAY_ON_READY)
	tree.root.add_child(emitter)
	await H.frames(tree, 3)
	if emitter.get_bound_instance_count() != 0:
		reason = "nothing to bind yet"
		return false
	var late := H.instance()
	emitter.add_child(late)
	await H.frames(tree, 2)
	if not late.is_bound() or emitter.get_bound_instance_count() != 1:
		reason = "a child added after play was not bound (count %d)" % emitter.get_bound_instance_count()
		return false
	var runtime := H.instance()
	tree.root.add_child(runtime)
	emitter.add_instance(runtime)
	await H.frames(tree, 2)
	if not runtime.is_bound() or emitter.get_bound_instance_count() != 2:
		reason = "an add_instance after play was not bound"
		return false
	emitter.free()
	runtime.free()
	listener.free()
	await H.frames(tree, 2)
	return true
