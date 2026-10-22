extends RefCounted

var reason := ""


func _frames(tree, n: int) -> void:
	for i in n:
		await tree.process_frame


func run(tree) -> bool:
	var original_upm = ProjectSettings.get_setting("amplitude_audio/engine/units_per_meter")
	ProjectSettings.set_setting("amplitude_audio/engine/units_per_meter", 100.0)
	var err: int = Amplitude.start()
	ProjectSettings.set_setting("amplitude_audio/engine/units_per_meter", original_upm)
	if err != OK:
		reason = "start() failed"
		return false
	var env := AmplitudeEnvironment2D.new()
	env.shape = AmplitudeEnvironment2D.SHAPE_SPHERE
	env.radius = 200.0
	env.blend_distance = 100.0
	tree.root.add_child(env)
	var entity := AmplitudeEntity2D.new()
	tree.root.add_child(entity)
	entity.global_position = Vector2(250, 0)
	await _frames(tree, 3)
	var f := float(entity._get_spatial_state_for_tests().env_factors.get(env.get_environment_id(), 0.0))
	if absf(f - 0.5) > 0.01:
		reason = "the 2D sphere factor at (250, 0) is %s, expected 0.5" % f
		return false
	entity.global_position = Vector2.ZERO
	await _frames(tree, 3)
	f = float(entity._get_spatial_state_for_tests().env_factors.get(env.get_environment_id(), 0.0))
	if not is_equal_approx(f, 1.0):
		reason = "the 2D entity at the origin should be inside (got %s)" % f
		return false
	# A box: size is (length along forward, width across), so a rotated box swaps the axes.
	env.shape = AmplitudeEnvironment2D.SHAPE_BOX
	env.size = Vector2(1000, 100)
	env.rotation = PI / 2.0
	entity.global_position = Vector2(0, 300)
	await _frames(tree, 3)
	f = float(entity._get_spatial_state_for_tests().env_factors.get(env.get_environment_id(), 0.0))
	if not is_equal_approx(f, 1.0):
		reason = "the rotated 2D box did not contain the entity along its length (got %s)" % f
		return false
	entity.free()
	env.free()
	await _frames(tree, 2)
	return true
