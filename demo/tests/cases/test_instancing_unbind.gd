extends RefCounted

var reason := ""
const H = preload("res://tests/support_instancing.gd")


func run(tree) -> bool:
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false
	var listener := H.listener(tree)
	var emitter := H.emitter(AmplitudeEmitter3D.INSTANCE_MODE_BLENDED, AmplitudeEmitter3D.PLAY_ON_READY)
	var freed := H.instance()
	var hidden := H.instance()
	var removed := H.instance()
	var kept := H.instance()
	for i in [freed, hidden, kept]:
		emitter.add_child(i)
	tree.root.add_child(removed)
	tree.root.add_child(emitter)
	emitter.add_instance(removed)
	await H.frames(tree, 3)
	if emitter.get_bound_instance_count() != 4:
		reason = "expected 4 bound, got %d" % emitter.get_bound_instance_count()
		return false
	freed.free()
	await H.frames(tree, 2)
	if emitter.get_bound_instance_count() != 3:
		reason = "freeing an instance did not drop the count (%d)" % emitter.get_bound_instance_count()
		return false
	hidden.visible = false
	await H.frames(tree, 2)
	if emitter.get_bound_instance_count() != 2 or hidden.is_bound():
		reason = "hiding an instance did not unbind it (%d)" % emitter.get_bound_instance_count()
		return false
	emitter.remove_instance(removed)
	await H.frames(tree, 2)
	if emitter.get_bound_instance_count() != 1 or removed.is_bound():
		reason = "remove_instance did not unbind (%d)" % emitter.get_bound_instance_count()
		return false
	hidden.visible = true
	await H.frames(tree, 2)
	if emitter.get_bound_instance_count() != 2 or not hidden.is_bound():
		reason = "showing the instance did not rebind it (%d)" % emitter.get_bound_instance_count()
		return false
	if not kept.is_bound():
		reason = "the untouched instance lost its binding"
		return false
	emitter.free()
	removed.free()
	listener.free()
	await H.frames(tree, 2)
	return true
