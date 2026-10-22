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
	tree.root.add_child(room)
	var entity := AmplitudeEntity3D.new()
	tree.root.add_child(entity)
	await _frames(tree, 3)
	var id: int = room.get_room_id()
	if entity._get_spatial_state_for_tests().room_id != id:
		reason = "setup: the entity did not get the room"
		return false
	# The room leaves and re-enters the tree in the same frame: its SDK room is removed and added again.
	tree.root.remove_child(room)
	tree.root.add_child(room)
	await _frames(tree, 3)
	if not room.is_valid() or entity._get_spatial_state_for_tests().room_id != room.get_room_id():
		reason = "the entity lost its room after the room was re-added in the same frame"
		return false
	entity.free()
	room.free()
	return true
