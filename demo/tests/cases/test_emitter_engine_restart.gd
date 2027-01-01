extends RefCounted

var reason := ""
var _log: Array[String] = []

const FOREST := 1659849577


func _on(name: String) -> void:
	_log.append(name)


func _frames(tree, n: int) -> void:
	for i in n:
		await tree.process_frame


## "started" comes from the audio thread: a busy machine can need more than a few frames.
func _wait_started(tree, n: int) -> void:
	var deadline := Time.get_ticks_msec() + 3000
	while _log.count("started") < n and Time.get_ticks_msec() < deadline:
		await tree.process_frame


func _make(tree, play_on: int) -> AmplitudeEmitter3D:
	var e := AmplitudeEmitter3D.new()
	var ref := AmplitudeSoundObjectRef.new()
	ref.id = FOREST
	e.sound = ref
	e.play_on = play_on
	e.started.connect(_on.bind("started"))
	e.stopped.connect(_on.bind("stopped"))
	return e


func run(tree) -> bool:
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false
	var listener := AmplitudeListener3D.new()
	tree.root.add_child(listener)
	listener.is_default = true
	var ready_e := _make(tree, AmplitudeEmitter3D.PLAY_ON_READY)
	var manual := _make(tree, AmplitudeEmitter3D.PLAY_ON_NONE)
	tree.root.add_child(ready_e)
	tree.root.add_child(manual)
	manual.play()
	await _wait_started(tree, 2)
	if not ready_e.is_playing() or not manual.is_playing():
		reason = "emitters not playing before the stop"
		return false

	_log.clear()
	Amplitude.stop()
	await _frames(tree, 3)
	if _log.count("stopped") != 2:
		reason = "engine stop: expected one stopped per emitter, got %s" % [_log]
		return false
	if ready_e.is_playing():
		reason = "still playing while the engine is stopped"
		return false

	_log.clear()
	if Amplitude.start() != OK:
		reason = "restart failed"
		return false
	await _wait_started(tree, 1)
	# Time for a second one, which must not come.
	await _frames(tree, 10)
	if not ready_e.is_playing():
		reason = "READY emitter did not replay after the engine restart"
		return false
	if _log.count("started") != 1:
		reason = "expected exactly one started (the READY emitter), got %s" % [_log]
		return false
	if manual.is_playing():
		reason = "play_on NONE emitter must not replay"
		return false

	ready_e.free()
	manual.free()
	listener.free()
	return true
