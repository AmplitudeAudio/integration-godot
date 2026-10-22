extends RefCounted

var reason := ""


func _frames(tree, n: int) -> void:
	for i in n:
		await tree.process_frame


func _hard(value: float) -> bool:
	return value == 0.0 or value == 1.0


func run(tree) -> bool:
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false
	var entity := AmplitudeEntity3D.new()
	tree.root.add_child(entity)
	var shapes := [
		AmplitudeEnvironment3D.SHAPE_BOX,
		AmplitudeEnvironment3D.SHAPE_SPHERE,
		AmplitudeEnvironment3D.SHAPE_CAPSULE,
		AmplitudeEnvironment3D.SHAPE_CONE,
	]
	for shape in shapes:
		var env := AmplitudeEnvironment3D.new()
		env.shape = shape
		env.radius = 0.0
		env.size = Vector3.ZERO
		env.half_height = 0.0
		env.height = 0.0
		env.blend_distance = -5.0
		if env.blend_distance != 0.0:
			reason = "a negative blend_distance was not clamped to 0"
			return false
		tree.root.add_child(env)
		for point in [Vector3.ZERO, Vector3(0.5, 0, 0), Vector3(3, 0, 0), Vector3(0, 0, -1)]:
			entity.global_position = point
			await _frames(tree, 3)
			var factors: Dictionary = entity._get_spatial_state_for_tests().env_factors
			var f := float(factors.get(env.get_environment_id(), 0.0))
			if is_nan(f) or not _hard(f):
				reason = "shape %s at %s: the factor %s is not a hard 0 or 1" % [shape, point, f]
				return false
		env.free()
		await _frames(tree, 2)
	entity.free()
	await _frames(tree, 2)
	return true
