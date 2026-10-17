extends RefCounted

# tiny_pool.config.json leaves exactly one entity slot for nodes. When an AmplitudeEntity3D leaves the tree while a
# voice still plays on it (detached emitter channel, play_on below it), its SDK entity must stay allocated (orphan
# record) so the slot is not recycled under the voice; it goes back once the voice is gone.

var reason := ""

const LOOP_ENTITY := 2000000007


func _sound() -> AmplitudeSoundObjectRef:
	var ref := AmplitudeSoundObjectRef.new()
	ref.id = LOOP_ENTITY
	return ref


func _frames(tree, n: int) -> void:
	for i in n:
		await tree.process_frame


func _start_tiny() -> bool:
	var original = ProjectSettings.get_setting("amplitude_audio/engine/config_file")
	ProjectSettings.set_setting("amplitude_audio/engine/config_file", "tiny_pool.config.amconfig")
	var err: int = Amplitude.start()
	ProjectSettings.set_setting("amplitude_audio/engine/config_file", original)
	return err == OK


func _check_slot_held(tree, ch: AmplitudeChannel, label: String) -> bool:
	# The orphan still holds the only slot: a new entity fails with exactly one error.
	print("EXPECT_ERRORS_BEGIN 1")
	var blocked := AmplitudeEntity3D.new()
	tree.root.add_child(blocked)
	print("EXPECT_ERRORS_END")
	blocked.free()
	if ch.get_state() != AmplitudeChannel.PLAYING:
		reason = "%s: the voice is not playing any more" % label
		return false
	ch.stop(0.0)
	await _frames(tree, 10)
	var fresh := AmplitudeEntity3D.new()
	tree.root.add_child(fresh)
	await _frames(tree, 2)
	fresh.free()
	await _frames(tree, 5)
	return true


func run(tree) -> bool:
	if not _start_tiny():
		reason = "start() failed with the tiny pool config"
		return false
	var listener := AmplitudeListener3D.new()
	tree.root.add_child(listener)
	listener.is_default = true

	# 1. A detached emitter channel (stop_on = NONE) below the entity.
	var entity := AmplitudeEntity3D.new()
	tree.root.add_child(entity)
	var emitter := AmplitudeEmitter3D.new()
	emitter.sound = _sound()
	emitter.stop_on = AmplitudeEmitter3D.STOP_ON_NONE
	entity.add_child(emitter)
	await _frames(tree, 5)
	var ch: AmplitudeChannel = emitter.get_channel()
	if ch == null:
		reason = "emitter below the entity did not start"
		return false
	entity.free()
	await _frames(tree, 3)
	if not await _check_slot_held(tree, ch, "emitter"):
		return false

	# 2. A play_on loop below the entity.
	var entity2 := AmplitudeEntity3D.new()
	tree.root.add_child(entity2)
	var child := Node3D.new()
	entity2.add_child(child)
	await _frames(tree, 2)
	var ch2: AmplitudeChannel = Amplitude.play_on(LOOP_ENTITY, child)
	if ch2 == null:
		reason = "play_on below the entity returned null"
		return false
	entity2.free()
	await _frames(tree, 3)
	if not await _check_slot_held(tree, ch2, "play_on"):
		return false
	listener.free()
	return true
