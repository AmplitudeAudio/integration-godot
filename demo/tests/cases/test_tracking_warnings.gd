extends RefCounted

var reason := ""


func _frames(tree, n: int) -> void:
	for i in n:
		await tree.process_frame


func run(tree) -> bool:
	var original = ProjectSettings.get_setting("amplitude_audio/engine/config_file")
	ProjectSettings.set_setting("amplitude_audio/engine/config_file", "no_tracking.config.amconfig")
	var err: int = Amplitude.start()
	ProjectSettings.set_setting("amplitude_audio/engine/config_file", original)
	if err != OK:
		reason = "start() failed with the no-tracking config"
		return false
	var first := AmplitudeRoom3D.new()
	print("EXPECT_WARNINGS_BEGIN 1")
	tree.root.add_child(first)
	print("EXPECT_WARNINGS_END")
	var second := AmplitudeRoom3D.new()
	print("EXPECT_WARNINGS_BEGIN 0")
	tree.root.add_child(second)
	print("EXPECT_WARNINGS_END")
	var entity := AmplitudeEntity3D.new()
	tree.root.add_child(entity)
	await _frames(tree, 3)
	if entity._get_spatial_state_for_tests().room_id != 0:
		reason = "an entity got a room although track_rooms is false"
		return false
	entity.free()
	first.free()
	second.free()
	await _frames(tree, 2)
	return true
