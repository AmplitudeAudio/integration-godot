extends RefCounted

var reason := ""
const H = preload("res://tests/support_instancing.gd")


func _make(tree, curve: Curve3D, closed: bool, spacing: float) -> AmplitudePathInstanceGenerator3D:
	var path := Path3D.new()
	path.curve = curve
	tree.root.add_child(path)
	var gen := AmplitudePathInstanceGenerator3D.new()
	gen.emitter = NodePath("../../Em")
	gen.spacing = spacing
	gen.closed = closed
	path.add_child(gen)
	return gen


func run(tree) -> bool:
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false
	var emitter := H.emitter(AmplitudeEmitter3D.INSTANCE_MODE_BLENDED)
	emitter.name = "Em"
	tree.root.add_child(emitter)

	var line := Curve3D.new()
	line.add_point(Vector3(0, 0, 0))
	line.add_point(Vector3(20, 0, 0))
	var gen := _make(tree, line, false, 5.0)
	if gen.get_generated_count() != 5:
		reason = "open line: expected 5 instances, got %d" % gen.get_generated_count()
		return false
	for i in 5:
		var n: Node3D = gen.get_child(i)
		if absf(n.global_position.x - 5.0 * i) > 0.05:
			reason = "instance %d at x=%f" % [i, n.global_position.x]
			return false
	gen.get_parent().free()

	var square := Curve3D.new()
	square.add_point(Vector3(0, 0, 0))
	square.add_point(Vector3(10, 0, 0))
	square.add_point(Vector3(10, 0, 10))
	square.add_point(Vector3(0, 0, 10))
	var closed_gen := _make(tree, square, true, 10.0)
	if closed_gen.get_generated_count() != 4:
		reason = "closed square: expected 4 instances, got %d" % closed_gen.get_generated_count()
		return false
	for i in 4:
		for j in range(i + 1, 4):
			if (closed_gen.get_child(i) as Node3D).global_position.distance_to((closed_gen.get_child(j) as Node3D).global_position) < 0.5:
				reason = "closed path duplicated a point (%d, %d)" % [i, j]
				return false
	closed_gen.get_parent().free()
	emitter.free()

	# 2D: a Path2D of length 2000 at spacing 500 under a 2D emitter.
	var e2 := AmplitudeEmitter2D.new()
	e2.name = "Em2"
	e2.play_on = AmplitudeEmitter2D.PLAY_ON_NONE
	var s2 := AmplitudeSoundObjectRef.new()
	s2.id = H.FOREST
	e2.sound = s2
	e2.instance_mode = AmplitudeEmitter2D.INSTANCE_MODE_BLENDED
	tree.root.add_child(e2)
	var curve2 := Curve2D.new()
	curve2.add_point(Vector2(0, 0))
	curve2.add_point(Vector2(2000, 0))
	var path2 := Path2D.new()
	path2.curve = curve2
	tree.root.add_child(path2)
	var g2 := AmplitudePathInstanceGenerator2D.new()
	g2.emitter = NodePath("../../Em2")
	path2.add_child(g2)
	if g2.get_generated_count() != 5:
		reason = "2D line: expected 5 instances, got %d" % g2.get_generated_count()
		return false
	if absf((g2.get_child(2) as Node2D).global_position.x - 1000.0) > 0.5:
		reason = "2D instance 2 not at x=1000"
		return false
	path2.free()
	e2.free()
	return true
