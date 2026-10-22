extends RefCounted

var reason := ""


func _frames(tree, n: int) -> void:
	for i in n:
		await tree.process_frame


func run(tree) -> bool:
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false
	var room := AmplitudeRoom3D.new()
	room.size = Vector3(10, 10, 10)
	tree.root.add_child(room)
	var entity := AmplitudeEntity3D.new()
	tree.root.add_child(entity)
	entity.global_position = Vector3(3, 0, 0)
	await _frames(tree, 3)
	if entity._get_spatial_state_for_tests().room_id != room.get_room_id():
		reason = "the entity should start inside the room"
		return false
	# No transform change: only the size shrinks, so the entity falls outside.
	room.size = Vector3(2, 2, 2)
	await _frames(tree, 3)
	if entity._get_spatial_state_for_tests().room_id != 0:
		reason = "a size change did not take effect without a transform change"
		return false
	room.size = Vector3(10, 10, 10)
	await _frames(tree, 3)
	if entity._get_spatial_state_for_tests().room_id != room.get_room_id():
		reason = "growing the room did not take the entity back in"
		return false
	entity.free()
	room.free()
	return true
