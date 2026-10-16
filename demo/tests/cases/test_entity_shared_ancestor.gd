extends RefCounted

var reason := ""


func run(tree) -> bool:
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false
	var e3 := AmplitudeEntity3D.new()
	var e2 := AmplitudeEntity2D.new()
	tree.root.add_child(e3)
	tree.root.add_child(e2)
	e3.directivity = 0.5
	e3.directivity_sharpness = 2.0
	e2.directivity = 0.25
	e2.directivity_sharpness = 3.0
	e2.depth = 3.0
	if not is_equal_approx(e3.directivity, 0.5) or not is_equal_approx(e3.directivity_sharpness, 2.0):
		reason = "3D directivity round-trip failed"
		return false
	if not is_equal_approx(e2.directivity, 0.25) or not is_equal_approx(e2.directivity_sharpness, 3.0):
		reason = "2D directivity round-trip failed"
		return false
	if not is_equal_approx(e2.depth, 3.0):
		reason = "2D depth round-trip failed"
		return false
	e3.position = Vector3(1, 2, 3)
	e2.position = Vector2(4, 5)
	for i in 10:
		await tree.process_frame
	e3.queue_free()
	e2.queue_free()
	await tree.process_frame
	# Ancestor sharing is asserted in test_emitter_spatialization.gd (Task 6).
	return true
