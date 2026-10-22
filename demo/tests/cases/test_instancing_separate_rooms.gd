extends RefCounted

var reason := ""
const H = preload("res://tests/support_instancing.gd")


func run(tree) -> bool:
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false
	var listener := H.listener(tree)
	var room := AmplitudeRoom3D.new()
	room.size = Vector3(4, 4, 4)
	room.position = Vector3(20, 0, 0)
	tree.root.add_child(room)
	for mode in [AmplitudeEmitter3D.INSTANCE_MODE_SEPARATE, AmplitudeEmitter3D.INSTANCE_MODE_BLENDED]:
		var emitter := H.emitter(mode, AmplitudeEmitter3D.PLAY_ON_READY)
		var inside := H.instance(Vector3(20, 0, 0))
		var outside := H.instance(Vector3(-20, 0, 0))
		tree.root.add_child(emitter)
		tree.root.add_child(inside)
		tree.root.add_child(outside)
		emitter.add_instance(inside)
		emitter.add_instance(outside)
		await H.frames(tree, 5)
		var in_room: int = inside._get_spatial_state_for_tests().room_id
		var out_room: int = outside._get_spatial_state_for_tests().room_id
		if mode == AmplitudeEmitter3D.INSTANCE_MODE_SEPARATE:
			if in_room != room.get_room_id() or out_room != 0:
				reason = "SEPARATE: inside %d (room %d), outside %d" % [in_room, room.get_room_id(), out_room]
				return false
			inside.global_position = Vector3(-20, 0, 0)
			await H.frames(tree, 4)
			if inside._get_spatial_state_for_tests().room_id != 0:
				reason = "SEPARATE: a moved instance kept its room"
				return false
		elif in_room != 0 or out_room != 0:
			reason = "BLENDED: room_id must stay 0, got %d / %d" % [in_room, out_room]
			return false
		emitter.free()
		inside.free()
		outside.free()
		await H.frames(tree, 2)
	room.free()
	listener.free()
	await H.frames(tree, 2)
	return true
