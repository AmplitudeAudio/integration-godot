extends RefCounted

var reason := ""
const H = preload("res://tests/support_instancing.gd")


func run(tree) -> bool:
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false
	var holder := Node3D.new()
	holder.name = "Holder"
	tree.root.add_child(holder)
	holder.owner = null
	var emitter := H.emitter(AmplitudeEmitter3D.INSTANCE_MODE_BLENDED)
	emitter.name = "Em"
	holder.add_child(emitter)
	emitter.owner = holder
	var gen := AmplitudePointInstanceGenerator3D.new()
	gen.name = "Gen"
	gen.points = PackedVector3Array([Vector3.ZERO, Vector3(1, 0, 0)])
	gen.emitter = NodePath("../Em")
	holder.add_child(gen)
	gen.owner = holder
	gen.generate()
	if gen.get_generated_count() != 2:
		reason = "expected 2 generated, got %d" % gen.get_generated_count()
		return false
	var packed := PackedScene.new()
	if packed.pack(holder) != OK:
		reason = "pack failed"
		return false
	var copy := packed.instantiate()
	var found := copy.find_children("*", "AmplitudeSoundInstance3D", true, false)
	var has_gen := copy.get_node_or_null("Gen") != null
	copy.free()
	if not found.is_empty():
		reason = "packed scene holds %d generated instances" % found.size()
		return false
	if not has_gen:
		reason = "the generator itself was not packed"
		return false
	holder.free()
	return true
