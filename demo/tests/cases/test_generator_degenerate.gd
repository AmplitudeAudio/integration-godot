extends RefCounted

var reason := ""
const H = preload("res://tests/support_instancing.gd")


func run(tree) -> bool:
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false
	var emitter := H.emitter(AmplitudeEmitter3D.INSTANCE_MODE_BLENDED)
	emitter.name = "Em"
	tree.root.add_child(emitter)

	var gen := AmplitudePathInstanceGenerator3D.new()
	gen.spacing = 0.0
	if absf(gen.spacing - 0.01) > 0.0001:
		reason = "spacing 0 was not clamped to 0.01 (got %f)" % gen.spacing
		return false
	gen.free()

	var no_curve := Path3D.new()
	tree.root.add_child(no_curve)
	var g1 := AmplitudePathInstanceGenerator3D.new()
	g1.emitter = NodePath("../../Em")
	no_curve.add_child(g1)
	g1.generate()
	if g1.get_generated_count() != 0:
		reason = "a path without a curve generated"
		return false
	no_curve.free()

	var one := Curve3D.new()
	one.add_point(Vector3.ZERO)
	var p1 := Path3D.new()
	p1.curve = one
	tree.root.add_child(p1)
	var g2 := AmplitudePathInstanceGenerator3D.new()
	g2.emitter = NodePath("../../Em")
	p1.add_child(g2)
	g2.generate()
	if g2.get_generated_count() != 0:
		reason = "a one-point path generated"
		return false
	p1.free()
	emitter.free()
	return true
