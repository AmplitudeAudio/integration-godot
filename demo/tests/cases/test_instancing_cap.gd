extends RefCounted

var reason := ""
const H = preload("res://tests/support_instancing.gd")


func run(tree) -> bool:
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false
	var listener := H.listener(tree)
	var emitter := H.emitter(AmplitudeEmitter3D.INSTANCE_MODE_BLENDED)
	tree.root.add_child(emitter)
	var nodes: Array = []
	for i in 1025:
		var n := H.instance()
		tree.root.add_child(n)
		emitter.add_instance(n)
		nodes.append(n)
	# One SDK warning (AddInstance refused) and one from the plugin, and nothing more over the next frames.
	print("EXPECT_WARNINGS_BEGIN 2")
	emitter.play()
	await H.frames(tree, 10)
	print("EXPECT_WARNINGS_END")
	if emitter.get_bound_instance_count() != 1024:
		reason = "expected 1024 bound, got %d" % emitter.get_bound_instance_count()
		return false
	emitter.free()
	for n in nodes:
		n.free()
	listener.free()
	await H.frames(tree, 2)
	return true
