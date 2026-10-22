extends RefCounted

var reason := ""
const H = preload("res://tests/support_obstruction.gd")


func run(tree) -> bool:
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false
	var entity := AmplitudeEntity3D.new()
	tree.root.add_child(entity)
	var emitter := H.emitter_3d(tree, Vector3.ZERO, AmplitudeEmitter3D.OBSTRUCTION_MODE_NONE, entity)
	if not emitter._get_configuration_warnings_for_tests().is_empty():
		reason = "no warning expected with mode NONE: %s" % [emitter._get_configuration_warnings_for_tests()]
		return false
	emitter.obstruction_mode = AmplitudeEmitter3D.OBSTRUCTION_MODE_SINGLE_RAY
	var warnings: PackedStringArray = emitter._get_configuration_warnings_for_tests()
	if warnings.is_empty() or not warnings[0].contains("ancestor AmplitudeEntity"):
		reason = "expected the ancestor warning, got %s" % [warnings]
		return false
	var event := AmplitudeEvent3D.new()
	var ref := AmplitudeEventRef.new()
	ref.id = 2000000002
	event.event = ref
	event.trigger_on = AmplitudeEvent3D.TRIGGER_ON_NONE
	event.obstruction_mode = AmplitudeEvent3D.OBSTRUCTION_MODE_MULTIPLE_RAYS
	entity.add_child(event)
	if event._get_configuration_warnings_for_tests().is_empty():
		reason = "the event under an entity did not warn"
		return false
	entity.free()
	await H.frames(tree, 2)
	return true
