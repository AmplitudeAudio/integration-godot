extends RefCounted
## Shared helpers of the obstruction cases. Not a case itself (the runner only loads test_*.gd).

const LOOP_ENTITY := 2000000007


static func frames(tree, n: int) -> void:
	for i in n:
		await tree.process_frame


static func physics_then_process(tree, p: int, n: int) -> void:
	for i in p:
		await tree.physics_frame
	for i in n:
		await tree.process_frame


static func listener_3d(tree, pos := Vector3.ZERO) -> AmplitudeListener3D:
	var l := AmplitudeListener3D.new()
	l.is_default = true
	tree.root.add_child(l)
	l.global_position = pos
	return l


static func emitter_3d(tree, pos: Vector3, mode: int, parent: Node = null) -> AmplitudeEmitter3D:
	var e := AmplitudeEmitter3D.new()
	var s := AmplitudeSoundObjectRef.new()
	s.id = LOOP_ENTITY
	e.sound = s
	e.obstruction_mode = mode
	(parent if parent != null else tree.root).add_child(e)
	e.global_position = pos
	return e


static func wall_3d(tree, pos: Vector3, size: Vector3) -> StaticBody3D:
	var body := StaticBody3D.new()
	var shape := CollisionShape3D.new()
	var box := BoxShape3D.new()
	box.size = size
	shape.shape = box
	body.add_child(shape)
	tree.root.add_child(body)
	body.global_position = pos
	return body


static func obstruction(node) -> float:
	return float(node._get_spatial_state_for_tests().obstruction)


static func occlusion(node) -> float:
	return float(node._get_spatial_state_for_tests().occlusion)
