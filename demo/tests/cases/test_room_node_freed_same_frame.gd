extends RefCounted

var reason := ""


func _frames(tree, n: int) -> void:
	for i in n:
		await tree.process_frame


func run(tree) -> bool:
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false
	# A room added and freed in the same frame.
	var flash := AmplitudeRoom3D.new()
	tree.root.add_child(flash)
	flash.free()
	await _frames(tree, 2)
	if Amplitude._get_spatial_stats_for_tests().rooms != 0:
		reason = "a room freed in the frame it was added is still in the world"
		return false

	# An entity freed while it sits inside a room, in the room's update frame.
	var room := AmplitudeRoom3D.new()
	tree.root.add_child(room)
	var entities: Array[AmplitudeEntity3D] = []
	for i in 4:
		var e := AmplitudeEntity3D.new()
		tree.root.add_child(e)
		entities.append(e)
	await _frames(tree, 3)
	room.size = Vector3(1, 1, 1)
	entities[0].free()
	entities[2].free()
	room.free()
	await _frames(tree, 3)
	if Amplitude._get_spatial_stats_for_tests().rooms != 0:
		reason = "the freed room is still in the world"
		return false
	for e in [entities[1], entities[3]]:
		if e._get_spatial_state_for_tests().room_id != 0:
			reason = "a surviving entity kept a room that was freed"
			return false
		e.free()
	await _frames(tree, 2)
	return true
