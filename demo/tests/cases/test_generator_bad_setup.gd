extends RefCounted

var reason := ""


func run(tree) -> bool:
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false
	var other := Node3D.new()
	other.name = "NotEmitter"
	tree.root.add_child(other)
	var point := AmplitudePointInstanceGenerator3D.new()
	point.points = PackedVector3Array([Vector3.ZERO])
	point.emitter = NodePath("../NotEmitter")
	point.generate_on_ready = false
	tree.root.add_child(point)
	if point.call("_get_configuration_warnings_for_tests").is_empty():
		reason = "point generator with a non-emitter target did not warn"
		return false

	var parent := Node3D.new()
	tree.root.add_child(parent)
	var emitter := AmplitudeEmitter3D.new()
	emitter.play_on = AmplitudeEmitter3D.PLAY_ON_NONE
	emitter.name = "Em"
	tree.root.add_child(emitter)
	var path_gen := AmplitudePathInstanceGenerator3D.new()
	path_gen.emitter = NodePath("../../Em")
	path_gen.generate_on_ready = false
	parent.add_child(path_gen)
	if path_gen.call("_get_configuration_warnings_for_tests").is_empty():
		reason = "path generator under a non-path did not warn"
		return false

	print("EXPECT_ERRORS_BEGIN 2")
	point.generate()
	path_gen.generate()
	print("EXPECT_ERRORS_END")
	if point.get_generated_count() != 0 or path_gen.get_generated_count() != 0:
		reason = "a bad setup generated instances"
		return false
	point.free()
	parent.free()
	emitter.free()
	other.free()
	return true
