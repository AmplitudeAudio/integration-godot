extends RefCounted

var reason := ""


func _frames(tree, n: int) -> void:
	for i in n:
		await tree.process_frame


func _factor(entity, env) -> float:
	var factors: Dictionary = entity._get_spatial_state_for_tests().env_factors
	return float(factors.get(env.get_environment_id(), 0.0))


# Each case: shape, a point inside, a point in the blend band with its expected factor, a point outside.
func _cases() -> Array:
	return [
		{"name": "box", "shape": AmplitudeEnvironment3D.SHAPE_BOX, "inside": Vector3.ZERO, "band": Vector3(2.5, 0, 0), "outside": Vector3(5, 0, 0)},
		{"name": "sphere", "shape": AmplitudeEnvironment3D.SHAPE_SPHERE, "inside": Vector3.ZERO, "band": Vector3(2.5, 0, 0), "outside": Vector3(4, 0, 0)},
		# Capsule: radius 2, half height 4 including the caps, so the axis (up) reaches 4.
		{"name": "capsule", "shape": AmplitudeEnvironment3D.SHAPE_CAPSULE, "inside": Vector3(0, 3, 0), "band": Vector3(0, 4.5, 0), "outside": Vector3(0, 7, 0)},
		# Cone: apex at the origin, opens along -Z, base radius 2 at height 6.
		{"name": "cone", "shape": AmplitudeEnvironment3D.SHAPE_CONE, "inside": Vector3(0, 0, -3), "band": Vector3(0, 0, -6.5), "outside": Vector3(0, 0, 3)},
	]


func run(tree) -> bool:
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false
	var entity := AmplitudeEntity3D.new()
	tree.root.add_child(entity)
	for c in _cases():
		var env := AmplitudeEnvironment3D.new()
		env.shape = c.shape
		env.blend_distance = 1.0
		tree.root.add_child(env)
		await _frames(tree, 2)
		if not env.is_valid():
			reason = "%s: the environment is not valid" % c.name
			return false
		entity.global_position = c.inside
		await _frames(tree, 3)
		if not is_equal_approx(_factor(entity, env), 1.0):
			reason = "%s: inside factor is %s, expected 1" % [c.name, _factor(entity, env)]
			return false
		entity.global_position = c.band
		await _frames(tree, 3)
		var band := _factor(entity, env)
		if absf(band - 0.5) > 0.01:
			reason = "%s: blend band factor is %s, expected 0.5" % [c.name, band]
			return false
		entity.global_position = c.outside
		await _frames(tree, 3)
		if _factor(entity, env) != 0.0:
			reason = "%s: outside factor is %s, expected 0" % [c.name, _factor(entity, env)]
			return false
		env.free()
		await _frames(tree, 2)
	entity.free()
	await _frames(tree, 2)
	return true
