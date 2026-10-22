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
	# The environments half: one warning for the first environment, none for the second, and no factor is pushed.
	var env_first := AmplitudeEnvironment3D.new()
	env_first.shape = AmplitudeEnvironment3D.SHAPE_SPHERE
	print("EXPECT_WARNINGS_BEGIN 1")
	tree.root.add_child(env_first)
	print("EXPECT_WARNINGS_END")
	var env_second := AmplitudeEnvironment3D.new()
	print("EXPECT_WARNINGS_BEGIN 0")
	tree.root.add_child(env_second)
	print("EXPECT_WARNINGS_END")
	await _frames(tree, 3)
	if not env_first.is_valid():
		reason = "the environment should still be created when track_environments is false: %s" % [entity._get_spatial_state_for_tests().env_factors]
		return false
	# The SDK computes its own factors in this mode; the plugin must not run its processor at all.
	if Amplitude._get_spatial_stats_for_tests().targets_updated_last_tick != 0:
		reason = "the plugin updated entity targets although track_rooms and track_environments are false"
		return false
	env_first.free()
	env_second.free()
	entity.free()
	first.free()
	second.free()
	await _frames(tree, 2)
	return true
