extends RefCounted

var reason := ""


func _frames(tree, n: int) -> void:
	for i in n:
		await tree.process_frame


func run(tree) -> bool:
	var original = ProjectSettings.get_setting("amplitude_audio/engine/config_file")
	ProjectSettings.set_setting("amplitude_audio/engine/config_file", "one_room.config.amconfig")
	var err: int = Amplitude.start()
	ProjectSettings.set_setting("amplitude_audio/engine/config_file", original)
	if err != OK:
		reason = "start() failed with the one-room config"
		return false
	var first := AmplitudeRoom3D.new()
	tree.root.add_child(first)
	var second := AmplitudeRoom3D.new()
	print("EXPECT_ERRORS_BEGIN 1")
	tree.root.add_child(second)
	print("EXPECT_ERRORS_END")
	await _frames(tree, 2)
	if not first.is_valid():
		reason = "the first room should be valid"
		return false
	if second.is_valid():
		reason = "the second room should be inert when the pool is full"
		return false
	var entity := AmplitudeEntity3D.new()
	tree.root.add_child(entity)
	await _frames(tree, 3)
	if entity._get_spatial_state_for_tests().room_id != first.get_room_id():
		reason = "the entity did not get the first room"
		return false
	if Amplitude._get_spatial_stats_for_tests().rooms != 1:
		reason = "the inert room must not be in the world"
		return false
	entity.free()
	first.free()
	second.free()
	await _frames(tree, 2)
	return true
