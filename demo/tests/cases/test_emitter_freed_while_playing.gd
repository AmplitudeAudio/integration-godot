extends RefCounted

var reason := ""

const FOREST := 1659849577


func _sound() -> AmplitudeSoundObjectRef:
	var ref := AmplitudeSoundObjectRef.new()
	ref.id = FOREST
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

	# EXIT_TREE (default): the channel is stopped.
	var stopping := AmplitudeEmitter3D.new()
	stopping.sound = _sound()
	tree.root.add_child(stopping)
	await _frames(tree, 5)
	var stopping_channel: AmplitudeChannel = stopping.get_channel()
	if stopping_channel == null:
		reason = "EXIT_TREE emitter did not start"
		return false
	stopping.free()
	await tree.create_timer(1.0).timeout
	if stopping_channel.get_state() != AmplitudeChannel.STOPPED:
		reason = "EXIT_TREE: channel still playing after the emitter was freed"
		return false

	# NONE with a position channel: keeps playing at its last position.
	for mode in [AmplitudeEmitter3D.SPATIALIZATION_POSITION, AmplitudeEmitter3D.SPATIALIZATION_AUTO]:
		var keeping := AmplitudeEmitter3D.new()
		keeping.sound = _sound()
		keeping.stop_on = AmplitudeEmitter3D.STOP_ON_NONE
		keeping.spatialization = mode
		tree.root.add_child(keeping)
		keeping.position = Vector3(2, 0, 1)
		await _frames(tree, 5)
		var kept: AmplitudeChannel = keeping.get_channel()
		if kept == null:
			reason = "NONE emitter (mode %d) did not start" % mode
			return false
		keeping.free()
		await tree.create_timer(1.0).timeout
		if kept.get_state() != AmplitudeChannel.PLAYING:
			reason = "NONE (mode %d): kept channel is not PLAYING (state %d)" % [mode, kept.get_state()]
			return false
		kept.stop(0.0)
		await _frames(tree, 3)

	# Same for 2D.
	var keeping2d := AmplitudeEmitter2D.new()
	keeping2d.sound = _sound()
	keeping2d.stop_on = AmplitudeEmitter2D.STOP_ON_NONE
	tree.root.add_child(keeping2d)
	await _frames(tree, 5)
	var kept2d: AmplitudeChannel = keeping2d.get_channel()
	keeping2d.free()
	await tree.create_timer(0.5).timeout
	if kept2d == null or kept2d.get_state() != AmplitudeChannel.PLAYING:
		reason = "2D NONE: kept channel is not PLAYING"
		return false
	kept2d.stop(0.0)

	Amplitude.stop()
	await tree.process_frame
	listener.free()
	return true
