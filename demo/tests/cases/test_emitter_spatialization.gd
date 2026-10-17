extends RefCounted

var reason := ""

const BEEP := 2000000001
const FOREST := 1659849577


func _sound(id: int) -> AmplitudeSoundObjectRef:
	var ref := AmplitudeSoundObjectRef.new()
	ref.id = id
	return ref


func _frames(tree, n: int) -> void:
	for i in n:
		await tree.process_frame


func run(tree) -> bool:
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false
	var listener := AmplitudeListener3D.new()
	tree.root.add_child(listener)
	listener.is_default = true

	for mode in [
		AmplitudeEmitter3D.SPATIALIZATION_AUTO,
		AmplitudeEmitter3D.SPATIALIZATION_ENTITY,
		AmplitudeEmitter3D.SPATIALIZATION_POSITION,
		AmplitudeEmitter3D.SPATIALIZATION_NONE,
	]:
		var e3 := AmplitudeEmitter3D.new()
		e3.sound = _sound(FOREST)
		e3.spatialization = mode
		e3.position = Vector3(3, 0, -2)
		tree.root.add_child(e3)
		var e2 := AmplitudeEmitter2D.new()
		e2.sound = _sound(FOREST)
		e2.spatialization = mode
		e2.position = Vector2(3, -2)
		tree.root.add_child(e2)
		await _frames(tree, 5)
		if not e3.is_playing() or not e2.is_playing():
			reason = "mode %d: 3D=%s 2D=%s playing" % [mode, e3.is_playing(), e2.is_playing()]
			return false
		var expects_private: bool = mode == AmplitudeEmitter3D.SPATIALIZATION_AUTO or mode == AmplitudeEmitter3D.SPATIALIZATION_ENTITY
		var owner3: Node = e3._get_entity_owner_for_tests()
		if expects_private and owner3 != e3:
			reason = "mode %d: expected the private entity (self), got %s" % [mode, owner3]
			return false
		if not expects_private and owner3 != null:
			reason = "mode %d: expected no entity, got %s" % [mode, owner3]
			return false
		# Moving a POSITION/attached emitter must not error.
		e3.position = Vector3(-3, 0, 2)
		await _frames(tree, 3)
		e3.free()
		e2.free()

	# An emitter under an AmplitudeEntity3D uses the ancestor entity.
	var entity := AmplitudeEntity3D.new()
	var child := AmplitudeEmitter3D.new()
	child.sound = _sound(FOREST)
	entity.add_child(child)
	tree.root.add_child(entity)
	await _frames(tree, 5)
	if child._get_entity_owner_for_tests() != entity:
		reason = "emitter under an entity does not use the ancestor: %s" % [child._get_entity_owner_for_tests()]
		return false
	if not child.is_playing():
		reason = "emitter under an entity is not playing"
		return false
	var entity2d := AmplitudeEntity2D.new()
	var child2d := AmplitudeEmitter2D.new()
	child2d.sound = _sound(FOREST)
	entity2d.add_child(child2d)
	tree.root.add_child(entity2d)
	await _frames(tree, 5)
	if child2d._get_entity_owner_for_tests() != entity2d:
		reason = "2D emitter under an entity does not use the ancestor"
		return false
	entity.free()
	entity2d.free()

	# Playing with no sound is a bad input: one error, no crash.
	var empty := AmplitudeEmitter3D.new()
	empty.play_on = AmplitudeEmitter3D.PLAY_ON_NONE
	tree.root.add_child(empty)
	print("EXPECT_ERRORS_BEGIN")
	empty.play()
	await _frames(tree, 2)
	print("EXPECT_ERRORS_END")
	if empty.is_playing():
		reason = "emitter with no sound is playing"
		return false
	empty.free()

	Amplitude.stop()
	await tree.process_frame
	listener.free()
	return true
