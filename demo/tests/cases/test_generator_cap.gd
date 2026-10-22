extends RefCounted

var reason := ""
const H = preload("res://tests/support_instancing.gd")


func run(tree) -> bool:
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false
	var emitter := H.emitter(AmplitudeEmitter3D.INSTANCE_MODE_BLENDED)
	emitter.name = "Em"
	tree.root.add_child(emitter)

	# 100 m at 0.05 m spacing would make 2000 instances: the generator stops at 1024 with one warning.
	var line := Curve3D.new()
	line.add_point(Vector3(0, 0, 0))
	line.add_point(Vector3(100, 0, 0))
	var path := Path3D.new()
	path.curve = line
	tree.root.add_child(path)
	var gen := AmplitudePathInstanceGenerator3D.new()
	gen.emitter = NodePath("../../Em")
	gen.spacing = 0.05
	print("EXPECT_WARNINGS_BEGIN 1")
	path.add_child(gen)
	await H.frames(tree, 3)
	print("EXPECT_WARNINGS_END")
	if gen.get_generated_count() != 1024:
		reason = "expected exactly 1024 generated instances, got %d" % gen.get_generated_count()
		return false
	if gen.get_child_count() != 1024:
		reason = "expected 1024 child nodes, got %d" % gen.get_child_count()
		return false
	path.free()
	emitter.free()
	await H.frames(tree, 2)
	return true
