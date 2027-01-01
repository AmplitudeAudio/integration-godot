extends RefCounted

var reason := ""
var _log: Array[String] = []

const BEEP := 2000000001
const FOREST := 1659849577


func _on(name: String) -> void:
	_log.append(name)


func _sound(id: int) -> AmplitudeSoundObjectRef:
	var ref := AmplitudeSoundObjectRef.new()
	ref.id = id
	return ref


func _wait_for(tree, name: String, n: int, timeout := 2.0) -> bool:
	var deadline := Time.get_ticks_msec() + int(timeout * 1000.0)
	while _log.count(name) < n and Time.get_ticks_msec() < deadline:
		await tree.process_frame
	return _log.count(name) >= n


func _frames(tree, n: int) -> void:
	for i in n:
		await tree.process_frame


func _connect_all(e) -> void:
	e.started.connect(_on.bind("started"))
	e.finished.connect(_on.bind("finished"))
	e.stopped.connect(_on.bind("stopped"))
	e.paused.connect(_on.bind("paused"))
	e.resumed.connect(_on.bind("resumed"))
	e.looped.connect(_on.bind("looped"))


func run(tree) -> bool:
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false
	var listener := AmplitudeListener3D.new()
	tree.root.add_child(listener)
	listener.is_default = true

	# Natural end: started, finished, stopped, once each, in order.
	var beep := AmplitudeEmitter3D.new()
	beep.sound = _sound(BEEP)
	beep.play_on = AmplitudeEmitter3D.PLAY_ON_NONE
	_connect_all(beep)
	tree.root.add_child(beep)
	beep.play()
	if not await _wait_for(tree, "stopped", 1):
		reason = "beep: timeout waiting for stopped; got %s" % [_log]
		return false
	await _frames(tree, 10)
	if _log != ["started", "finished", "stopped"]:
		reason = "beep: expected [started, finished, stopped], got %s" % [_log]
		return false
	beep.free()

	# Explicit stop of a loop: stopped but not finished.
	_log.clear()
	var loop := AmplitudeEmitter3D.new()
	loop.sound = _sound(FOREST)
	loop.play_on = AmplitudeEmitter3D.PLAY_ON_NONE
	_connect_all(loop)
	tree.root.add_child(loop)
	loop.play()
	if not await _wait_for(tree, "started", 1):
		reason = "loop: no started signal; got %s" % [_log]
		return false

	loop.pause()
	if not await _wait_for(tree, "paused", 1):
		reason = "pause(): no paused signal; got %s" % [_log]
		return false
	loop.resume()
	if not await _wait_for(tree, "resumed", 1):
		reason = "resume(): no resumed signal; got %s" % [_log]
		return false

	_log.clear()
	loop.stop(0.0)
	if not await _wait_for(tree, "stopped", 1):
		reason = "loop: timeout waiting for stopped; got %s" % [_log]
		return false
	await _frames(tree, 10)
	if _log != ["stopped"]:
		reason = "loop: explicit stop should fire only stopped, got %s" % [_log]
		return false

	# Restart: the old channel's stopped must not re-emit on the emitter.
	_log.clear()
	loop.play()
	# A sound that is replaced before the audio thread gets to it never begins.
	await _wait_for(tree, "started", 1)
	loop.play()
	await _wait_for(tree, "started", 2)
	await _frames(tree, 10)
	if _log.count("stopped") != 0:
		reason = "restart re-emitted stopped: %s" % [_log]
		return false
	if _log.count("started") != 2:
		reason = "restart: expected 2 started, got %s" % [_log]
		return false
	if not loop.is_playing():
		reason = "not playing after restart"
		return false
	loop.free()

	Amplitude.stop()
	await tree.process_frame
	listener.free()
	return true
