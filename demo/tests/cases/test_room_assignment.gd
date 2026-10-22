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
	room.size = Vector3(4, 3, 4)
	tree.root.add_child(room)
	var entity := AmplitudeEntity3D.new()
	tree.root.add_child(entity)
	await _frames(tree, 3)
	if not room.is_valid():
		reason = "the room is not valid"
		return false
	var state: Dictionary = entity._get_spatial_state_for_tests()
	if not state.valid or state.room_id != room.get_room_id():
		reason = "entity inside the room: room_id %s, expected %s" % [state.get("room_id"), room.get_room_id()]
		return false
	entity.global_position = Vector3(10, 0, 0)
	await _frames(tree, 3)
	state = entity._get_spatial_state_for_tests()
	if state.room_id != 0:
		reason = "entity outside the room still has room_id %s" % state.room_id
		return false
	entity.global_position = Vector3(0, 0, 0)
	await _frames(tree, 3)
	if entity._get_spatial_state_for_tests().room_id != room.get_room_id():
		reason = "entity moved back inside did not get the room again"
		return false
	var stats: Dictionary = Amplitude._get_spatial_stats_for_tests()
	if stats.rooms != 1 or stats.targets < 1:
		reason = "unexpected stats %s" % [stats]
		return false
	entity.free()
	room.free()
	await _frames(tree, 2)
	return true
