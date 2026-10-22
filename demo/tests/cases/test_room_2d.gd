extends RefCounted

var reason := ""


func _frames(tree, n: int) -> void:
	for i in n:
		await tree.process_frame


func run(tree) -> bool:
	var original_upm = ProjectSettings.get_setting("amplitude_audio/engine/units_per_meter")
	ProjectSettings.set_setting("amplitude_audio/engine/units_per_meter", 100.0)
	var err: int = Amplitude.start()
	ProjectSettings.set_setting("amplitude_audio/engine/units_per_meter", original_upm)
	if err != OK:
		reason = "start() failed"
		return false
	var room := AmplitudeRoom2D.new()
	room.size = Vector2(400, 400)
	room.height = 300.0
	tree.root.add_child(room)
	var entity := AmplitudeEntity2D.new()
	tree.root.add_child(entity)
	await _frames(tree, 3)
	if not room.is_valid() or entity._get_spatial_state_for_tests().room_id != room.get_room_id():
		reason = "the 2D entity at the origin did not get the 2D room"
		return false
	entity.global_position = Vector2(1000, 0)
	await _frames(tree, 3)
	if entity._get_spatial_state_for_tests().room_id != 0:
		reason = "the 2D entity at (1000, 0) should have no room"
		return false
	# Rotated room: size.x runs along the room's local +X.
	room.rotation = PI / 2.0
	room.size = Vector2(1000, 100)
	entity.global_position = Vector2(0, 300)
	await _frames(tree, 3)
	if entity._get_spatial_state_for_tests().room_id != room.get_room_id():
		reason = "the rotated 2D room did not contain the entity along its length"
		return false
	entity.free()
	room.free()
	await _frames(tree, 2)
	return true
