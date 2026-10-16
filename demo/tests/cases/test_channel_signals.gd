extends RefCounted

var reason := ""
var _log: Array[String] = []

const BEEP := 2000000001
const FOREST := 1659849577


func _on(name: String) -> void:
	_log.append(name)


func _wait_for(tree, count_of: String, n: int, timeout := 2.0) -> bool:
	var deadline := Time.get_ticks_msec() + int(timeout * 1000.0)
	while _log.count(count_of) < n and Time.get_ticks_msec() < deadline:
		await tree.process_frame
	return _log.count(count_of) >= n


func run(tree) -> bool:
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false
	var listener := AmplitudeListener3D.new()
	tree.root.add_child(listener)
	listener.is_default = true
	await tree.process_frame

	var ch: AmplitudeChannel = Amplitude._test_play(BEEP)
	if ch == null:
		reason = "_test_play(beep) returned null"
		return false
	ch.began.connect(_on.bind("began"))
	ch.ended.connect(_on.bind("ended"))
	ch.stopped.connect(_on.bind("stopped"))
	if not await _wait_for(tree, "stopped", 1):
		reason = "timeout waiting for stopped; got %s" % [_log]
		return false
	for i in 10:
		await tree.process_frame
	if _log != ["began", "ended", "stopped"]:
		reason = "expected [began, ended, stopped] once each in order, got %s" % [_log]
		return false

	_log.clear()
	var loop: AmplitudeChannel = Amplitude._test_play(FOREST)
	if loop == null:
		reason = "_test_play(forest) returned null"
		return false
	loop.ended.connect(_on.bind("ended"))
	loop.stopped.connect(_on.bind("stopped"))
	for i in 10:
		await tree.process_frame
	loop.stop(0.0)
	if not await _wait_for(tree, "stopped", 1):
		reason = "timeout waiting for stopped after stop(0); got %s" % [_log]
		return false
	for i in 10:
		await tree.process_frame
	if _log != ["stopped"]:
		reason = "explicit stop should fire only stopped, got %s" % [_log]
		return false

	Amplitude.stop()
	await tree.process_frame
	listener.free()
	return true
