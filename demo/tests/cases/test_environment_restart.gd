extends RefCounted

var reason := ""


func _frames(tree, n: int) -> void:
	for i in n:
		await tree.process_frame


func run(tree) -> bool:
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false
	var env := AmplitudeEnvironment3D.new()
	env.shape = AmplitudeEnvironment3D.SHAPE_SPHERE
	tree.root.add_child(env)
	var entity := AmplitudeEntity3D.new()
	tree.root.add_child(entity)
	await _frames(tree, 3)
	var id: int = env.get_environment_id()
	if not is_equal_approx(float(entity._get_spatial_state_for_tests().env_factors.get(id, 0.0)), 1.0):
		reason = "setup: the entity did not get factor 1"
		return false
	Amplitude.stop()
	await _frames(tree, 2)
	if env.is_valid():
		reason = "the environment is still valid after the engine stopped"
		return false
	if Amplitude.start() != OK:
		reason = "restart failed"
		return false
	await _frames(tree, 3)
	if not env.is_valid() or env.get_environment_id() != id:
		reason = "the environment did not come back with the same id"
		return false
	if not is_equal_approx(float(entity._get_spatial_state_for_tests().env_factors.get(id, 0.0)), 1.0):
		reason = "the factor was not re-pushed after the restart"
		return false
	entity.free()
	env.free()
	await _frames(tree, 2)
	return true
