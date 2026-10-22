extends RefCounted

var reason := ""


func _frames(tree, n: int) -> void:
	for i in n:
		await tree.process_frame


func run(tree) -> bool:
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false
	var big := AmplitudeRoom3D.new()
	big.size = Vector3(10, 10, 10)
	var small := AmplitudeRoom3D.new()
	small.size = Vector3(2, 2, 2)
	tree.root.add_child(big)
	tree.root.add_child(small)
	var entity := AmplitudeEntity3D.new()
	tree.root.add_child(entity)
	await _frames(tree, 3)
	if entity._get_spatial_state_for_tests().room_id != small.get_room_id():
		reason = "the nested small room was not picked"
		return false
	entity.global_position = Vector3(4, 0, 0)
	await _frames(tree, 3)
	if entity._get_spatial_state_for_tests().room_id != big.get_room_id():
		reason = "outside the small room, the big one was not picked"
		return false
	entity.free()
	small.free()
	big.free()
	await _frames(tree, 2)
	return true
