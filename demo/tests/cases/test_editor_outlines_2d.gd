extends RefCounted

var reason := ""


func _bounds(points: PackedVector2Array) -> Rect2:
	var r := Rect2(points[0], Vector2.ZERO)
	for p in points:
		r = r.expand(p)
	return r


func _max_distance(points: PackedVector2Array) -> float:
	var m := 0.0
	for p in points:
		m = maxf(m, p.length())
	return m


func run(tree) -> bool:
	# Room: size (200, 100) gives an 8-point rectangle.
	var room := AmplitudeRoom2D.new()
	room.size = Vector2(200, 100)
	tree.root.add_child(room)
	var points: PackedVector2Array = room._get_editor_outline_for_tests()
	if points.size() != 8:
		reason = "the room outline has %d points, expected 8" % points.size()
		return false
	var b := _bounds(points)
	if not (is_equal_approx(b.position.x, -100.0) and is_equal_approx(b.end.x, 100.0) and is_equal_approx(b.position.y, -50.0) and is_equal_approx(b.end.y, 50.0)):
		reason = "the room bounds are %s, expected x +-100 and y +-50" % b
		return false

	# Review Focus 1: the node scale does not change the drawn size (the points are divided by it).
	room.scale = Vector2(2, 0.5)
	var scaled: PackedVector2Array = room._get_editor_outline_for_tests()
	if scaled.size() != points.size():
		reason = "the scaled room outline has %d points" % scaled.size()
		return false
	for i in scaled.size():
		var world: Vector2 = scaled[i] * room.scale
		if not world.is_equal_approx(points[i]):
			reason = "scaled point %d is %s in the world, expected %s" % [i, world, points[i]]
			return false

	# Environment: a sphere with a blend shell is two 24-segment circles.
	var env := AmplitudeEnvironment2D.new()
	env.shape = AmplitudeEnvironment2D.SHAPE_SPHERE
	env.radius = 50.0
	env.blend_distance = 10.0
	tree.root.add_child(env)
	points = env._get_editor_outline_for_tests()
	if points.size() != 96:
		reason = "the sphere outline has %d points, expected 96" % points.size()
		return false
	if absf(_max_distance(points) - 60.0) > 0.01:
		reason = "the sphere outline reaches %s, expected 60" % _max_distance(points)
		return false

	# A cone has its base at the forward distance.
	env.blend_distance = 0.0
	env.shape = AmplitudeEnvironment2D.SHAPE_CONE
	env.radius = 20.0
	env.height = 80.0
	points = env._get_editor_outline_for_tests()
	var found := false
	for p in points:
		if p.is_equal_approx(Vector2(80, 20)):
			found = true
	if not found:
		reason = "the cone outline has no vertex at (80, 20): %s" % [points]
		return false

	# Emitter: the injected attenuation, in metres times units_per_meter.
	ProjectSettings.set_setting("amplitude_audio/engine/units_per_meter", 100.0)
	var emitter := AmplitudeEmitter2D.new()
	tree.root.add_child(emitter)
	if emitter._get_editor_outline_for_tests().size() != 0:
		reason = "an emitter without an attenuation has an outline"
		return false
	emitter._set_editor_attenuation({kind = 0, inner = PackedFloat32Array([1]), outer = PackedFloat32Array([10])})
	points = emitter._get_editor_outline_for_tests()
	if points.size() != 96 or absf(_max_distance(points) - 1000.0) > 0.1:
		reason = "the attenuation outline has %d points reaching %s, expected 96 and 1000" % [points.size(), _max_distance(points)]
		return false
	emitter._set_editor_attenuation({})
	if emitter._get_editor_outline_for_tests().size() != 0:
		reason = "an empty attenuation must clear the outline"
		return false

	# Malformed dictionaries give no outline and no error.
	var bad := [
		{kind = 0, inner = PackedFloat32Array([1])},
		{kind = "sphere", inner = PackedFloat32Array([1]), outer = PackedFloat32Array([10])},
		{kind = 0, inner = [1.0], outer = PackedFloat32Array([10])},
		{kind = 9, inner = PackedFloat32Array([1]), outer = PackedFloat32Array([10])},
	]
	for d in bad:
		emitter._set_editor_attenuation(d)
		if emitter._get_editor_outline_for_tests().size() != 0:
			reason = "a malformed attenuation %s drew an outline" % [d]
			return false

	# A sound instance: a circle and the forward line.
	var instance := AmplitudeSoundInstance2D.new()
	tree.root.add_child(instance)
	points = instance._get_editor_outline_for_tests()
	if points.size() != 50 or not points[48].is_equal_approx(Vector2.ZERO) or not points[49].is_equal_approx(Vector2(50, 0)):
		reason = "the instance outline is wrong: %d points, tail %s" % [points.size(), points.slice(46)]
		return false
	return true
