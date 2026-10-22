extends RefCounted

var reason := ""
const H = preload("res://tests/support_instancing.gd")


func run(tree) -> bool:
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false
	var listener := H.listener(tree)
	var emitter := H.emitter(AmplitudeEmitter3D.INSTANCE_MODE_BLENDED)
	emitter.spatialization = AmplitudeEmitter3D.SPATIALIZATION_POSITION
	var inst := H.instance()
	emitter.add_child(inst)
	tree.root.add_child(emitter)
	var warnings: PackedStringArray = emitter._get_configuration_warnings_for_tests()
	if warnings.is_empty():
		reason = "POSITION + instancing gave no configuration warning"
		return false
	emitter.spatialization = AmplitudeEmitter3D.SPATIALIZATION_AUTO
	if not emitter._get_configuration_warnings_for_tests().is_empty():
		reason = "the warning stays after the spatialization is fixed"
		return false
	emitter.spatialization = AmplitudeEmitter3D.SPATIALIZATION_POSITION
	print("EXPECT_WARNINGS_BEGIN 1")
	emitter.play()
	print("EXPECT_WARNINGS_END")
	await H.frames(tree, 3)
	if emitter.get_bound_instance_count() != 0 or inst.is_bound():
		reason = "instances were bound with POSITION spatialization"
		return false
	if not emitter.is_playing():
		reason = "the sound itself must still play"
		return false
	emitter.free()
	listener.free()
	await H.frames(tree, 2)
	return true
