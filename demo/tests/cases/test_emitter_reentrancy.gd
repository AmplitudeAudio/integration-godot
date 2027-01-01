extends RefCounted

var reason := ""
var _log: Array[String] = []
var _victim: Node = null
var _replays := 0

const BEEP := 2000000001


func _on(name: String) -> void:
	_log.append(name)


func _beep() -> AmplitudeSoundObjectRef:
	var ref := AmplitudeSoundObjectRef.new()
	ref.id = BEEP
	return ref


func _wait_for(tree, name: String, n: int, timeout := 3.0) -> bool:
	var deadline := Time.get_ticks_msec() + int(timeout * 1000.0)
	while _log.count(name) < n and Time.get_ticks_msec() < deadline:
		await tree.process_frame
	return _log.count(name) >= n


func _frames(tree, n: int) -> void:
	for i in n:
		await tree.process_frame


func _make(tree) -> AmplitudeEmitter3D:
	var e := AmplitudeEmitter3D.new()
	e.sound = _beep()
	e.play_on = AmplitudeEmitter3D.PLAY_ON_NONE
	e.started.connect(_on.bind("started"))
	e.finished.connect(_on.bind("finished"))
	e.stopped.connect(_on.bind("stopped"))
	tree.root.add_child(e)
	return e


func _replay_once(e: AmplitudeEmitter3D) -> void:
	_replays += 1
	if _replays == 1:
		e.play()


func _free_victim() -> void:
	if is_instance_valid(_victim):
		_victim.queue_free()


func run(tree) -> bool:
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false
	var listener := AmplitudeListener3D.new()
	tree.root.add_child(listener)
	listener.is_default = true

	# play() inside finished: a second started arrives.
	var a := _make(tree)
	a.finished.connect(_replay_once.bind(a))
	a.play()
	if not await _wait_for(tree, "started", 2):
		reason = "play() in finished: no second started; got %s" % [_log]
		return false
	await _frames(tree, 5)
	a.stop(0.0)
	await _frames(tree, 5)
	a.free()

	# play() inside stopped.
	_log.clear()
	_replays = 0
	var b := _make(tree)
	b.stopped.connect(_replay_once.bind(b))
	b.play()
	if not await _wait_for(tree, "started", 2):
		reason = "play() in stopped: no second started; got %s" % [_log]
		return false
	await _frames(tree, 5)
	b.stop(0.0)
	await _frames(tree, 5)
	b.free()

	# Freeing the emitter inside started.
	_log.clear()
	var c := _make(tree)
	_victim = c
	c.started.connect(_free_victim)
	c.play()
	await _wait_for(tree, "started", 1)
	await _frames(tree, 2)
	if is_instance_valid(c) and not c.is_queued_for_deletion():
		reason = "emitter not freed in started"
		return false

	# Freeing the emitter inside finished.
	_log.clear()
	var d := _make(tree)
	_victim = d
	d.finished.connect(_free_victim)
	d.play()
	await _wait_for(tree, "finished", 1)
	await _frames(tree, 2)
	if is_instance_valid(d) and not d.is_queued_for_deletion():
		reason = "emitter not freed in finished"
		return false

	Amplitude.stop()
	await tree.process_frame
	listener.free()
	return true
