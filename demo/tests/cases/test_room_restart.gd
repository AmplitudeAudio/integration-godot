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
	var id: int = room.get_room_id()
	if not room.is_valid() or entity._get_spatial_state_for_tests().room_id != id:
		reason = "setup: the entity did not get the room"
		return false

	Amplitude.stop()
	await _frames(tree, 2)
	if room.is_valid():
		reason = "the room is still valid after the engine stopped"
		return false
	if Amplitude.start() != OK:
		reason = "restart failed"
		return false
	await _frames(tree, 3)
	if not room.is_valid() or room.get_room_id() != id:
		reason = "the room did not come back with the same id"
		return false
	if entity._get_spatial_state_for_tests().room_id != id:
		reason = "the entity was not reassigned after the restart"
		return false
	entity.free()
	room.free()
	return true
