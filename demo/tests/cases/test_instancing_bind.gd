extends RefCounted

var reason := ""
const H = preload("res://tests/support_instancing.gd")


func run(tree) -> bool:
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false
	var listener := H.listener(tree)
	var emitter := H.emitter(AmplitudeEmitter3D.INSTANCE_MODE_BLENDED)
	var child_a := H.instance(Vector3(1, 0, 0))
	var child_b := H.instance(Vector3(2, 0, 0))
	child_b.weight = 0.5
	emitter.add_child(child_a)
	emitter.add_child(child_b)
	var listed := H.instance(Vector3(3, 0, 0))
	tree.root.add_child(listed)
	emitter.instances = [NodePath("../" + str(listed.get_path()).get_file())]
	var added := H.instance(Vector3(4, 0, 0))
	tree.root.add_child(added)
	tree.root.add_child(emitter)
	emitter.add_instance(added)
	emitter.play()
	await H.frames(tree, 3)
	if not emitter.is_playing():
		reason = "emitter is not playing"
		return false
	if emitter.get_bound_instance_count() != 4:
		reason = "expected 4 bound instances, got %d" % emitter.get_bound_instance_count()
		return false
	var ids := {}
	for i in [child_a, child_b, listed, added]:
		if not i.is_bound():
			reason = "an instance is not bound"
			return false
		ids[i.get_bound_id()] = true
	if ids.size() != 4:
		reason = "instance ids are not distinct: %s" % [ids.keys()]
		return false
	var st: Dictionary = child_b._get_spatial_state_for_tests()
	if not st.bound or absf(st.weight - 0.5) > 0.001:
		reason = "weight did not reach the SDK: %s" % [st]
		return false
	child_a.weight = 0.25
	if absf(child_a._get_spatial_state_for_tests().weight - 0.25) > 0.001:
		reason = "the weight setter did not push immediately"
		return false
	emitter.free()
	await H.frames(tree, 2)
	if added.is_bound() or listed.is_bound():
		reason = "instances stay bound after the emitter was freed"
		return false
	listed.free()
	added.free()
	listener.free()
	return true
