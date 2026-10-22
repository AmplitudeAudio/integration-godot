extends RefCounted

var reason := ""
const H = preload("res://tests/support_obstruction.gd")


func _character(tree, pos: Vector3) -> CharacterBody3D:
	var body := CharacterBody3D.new()
	var shape := CollisionShape3D.new()
	var capsule := CapsuleShape3D.new()
	capsule.radius = 1.0
	capsule.height = 3.0
	shape.shape = capsule
	body.add_child(shape)
	tree.root.add_child(body)
	body.global_position = pos
	return body


func run(tree) -> bool:
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false
	var source_body := _character(tree, Vector3(0, 0, -10))
	var listener_body := _character(tree, Vector3.ZERO)
	var listener := AmplitudeListener3D.new()
	listener.is_default = true
	listener_body.add_child(listener)
	var emitter := H.emitter_3d(tree, Vector3.ZERO, AmplitudeEmitter3D.OBSTRUCTION_MODE_SINGLE_RAY, source_body)
	emitter.position = Vector3.ZERO
	await H.physics_then_process(tree, 2, 5)
	# Control: an unfiltered ray between the two nodes does hit a capsule, so only the ignore rules keep it clear.
	var query := PhysicsRayQueryParameters3D.create(Vector3(0, 0, -10), Vector3.ZERO)
	query.hit_from_inside = false
	if listener.get_world_3d().direct_space_state.intersect_ray(query).is_empty():
		reason = "setup: the unfiltered ray hits nothing"
		return false
	var peak := 0.0
	for i in 30:
		await tree.process_frame
		peak = maxf(peak, H.obstruction(emitter))
	if peak > 0.001:
		reason = "the capsules around the emitter and the listener blocked the ray (peak %s)" % peak
		return false
	var stats: Dictionary = Amplitude._get_spatial_stats_for_tests()
	if stats.sources < 1:
		reason = "the emitter was never a source (%s)" % [stats]
		return false
	source_body.free()
	listener_body.free()
	await H.frames(tree, 2)
	return true
