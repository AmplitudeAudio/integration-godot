extends RefCounted

var reason := ""

const FOREST := 1659849577


func _sound(id: int) -> AmplitudeSoundObjectRef:
	var ref := AmplitudeSoundObjectRef.new()
	ref.id = id
	return ref


func run(tree) -> bool:
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false
	var listener := AmplitudeListener3D.new()
	tree.root.add_child(listener)
	listener.is_default = true

	# play_on = READY (default) plays the looping sound once in the tree.
	var emitter := AmplitudeEmitter3D.new()
	emitter.sound = _sound(FOREST)
	tree.root.add_child(emitter)
	for i in 3:
		await tree.process_frame
	if not emitter.is_playing():
		reason = "play_on READY: not playing after 3 frames"
		return false
	var channel: AmplitudeChannel = emitter.get_channel()
	if channel == null:
		reason = "get_channel() is null while playing"
		return false

	# stop_on = EXIT_TREE (default): leaving the tree stops the channel.
	tree.root.remove_child(emitter)
	for i in 3:
		await tree.process_frame
	if channel.get_state() != AmplitudeChannel.STOPPED:
		reason = "channel not STOPPED after remove_child"
		return false
	if emitter.is_playing():
		reason = "is_playing() after remove_child"
		return false
	emitter.free()

	# play_on = NONE waits for play().
	var manual := AmplitudeEmitter3D.new()
	manual.sound = _sound(FOREST)
	manual.play_on = AmplitudeEmitter3D.PLAY_ON_NONE
	tree.root.add_child(manual)
	for i in 3:
		await tree.process_frame
	if manual.is_playing():
		reason = "play_on NONE: playing before play()"
		return false
	manual.play()
	for i in 3:
		await tree.process_frame
	if not manual.is_playing():
		reason = "play_on NONE: not playing after play()"
		return false
	manual.stop(0.0)
	for i in 3:
		await tree.process_frame
	if manual.is_playing():
		reason = "still playing after stop()"
		return false
	manual.free()

	# The 2D variant plays too.
	var emitter2d := AmplitudeEmitter2D.new()
	emitter2d.sound = _sound(FOREST)
	tree.root.add_child(emitter2d)
	for i in 3:
		await tree.process_frame
	var playing2d: bool = emitter2d.is_playing()
	emitter2d.free()
	if not playing2d:
		reason = "2D emitter not playing"
		return false

	Amplitude.stop()
	await tree.process_frame
	listener.free()
	return true
