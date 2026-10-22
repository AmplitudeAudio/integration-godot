extends RefCounted

var reason := ""
const H = preload("res://tests/support_instancing.gd")


func run(tree) -> bool:
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false
	var listener := H.listener(tree)
	var emitter := H.emitter(AmplitudeEmitter3D.INSTANCE_MODE_BLENDED)
	emitter.name = "Em"
	tree.root.add_child(emitter)
	var gen := AmplitudePointInstanceGenerator3D.new()
	gen.position = Vector3(10, 0, 0)
	gen.points = PackedVector3Array([Vector3(0, 0, 0), Vector3(1, 0, 0), Vector3(0, 0, 2)])
	gen.emitter = NodePath("../Em")
	tree.root.add_child(gen)
	if gen.get_generated_count() != 3 or gen.get_child_count() != 3:
		reason = "expected 3 generated instances, got %d / %d children" % [gen.get_generated_count(), gen.get_child_count()]
		return false
	var expected := [Vector3(10, 0, 0), Vector3(11, 0, 0), Vector3(10, 0, 2)]
	for i in 3:
		var n := gen.get_child(i)
		if not n is AmplitudeSoundInstance3D:
			reason = "child %d is not an instance" % i
			return false
		if (n.global_position - expected[i]).length() > 0.001:
			reason = "child %d at %s, expected %s" % [i, n.global_position, expected[i]]
			return false
		if n.owner != null:
			reason = "generated instance has an owner"
			return false
	emitter.play()
	await H.frames(tree, 3)
	if emitter.get_bound_instance_count() != 3:
		reason = "expected 3 bound, got %d" % emitter.get_bound_instance_count()
		return false
	gen.clear()
	await H.frames(tree, 2)
	if gen.get_generated_count() != 0 or gen.get_child_count() != 0:
		reason = "clear() left %d generated / %d children" % [gen.get_generated_count(), gen.get_child_count()]
		return false
	if emitter.get_bound_instance_count() != 0:
		reason = "clear() left %d bound" % emitter.get_bound_instance_count()
		return false
	gen.generate()
	if gen.get_generated_count() != 3:
		reason = "regenerate gave %d" % gen.get_generated_count()
		return false
	gen.free()
	emitter.free()
	listener.free()
	return true
