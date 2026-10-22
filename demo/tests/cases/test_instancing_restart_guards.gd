extends RefCounted

var reason := ""
var _log: Array[String] = []
const H = preload("res://tests/support_instancing.gd")


func _on(name: String) -> void:
	_log.append(name)


func run(tree) -> bool:
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false
	var listener := H.listener(tree)

	# Exit while the restart is pending: nothing replays, no error.
	var a := H.emitter(AmplitudeEmitter3D.INSTANCE_MODE_BLENDED, AmplitudeEmitter3D.PLAY_ON_READY)
	a.started.connect(_on.bind("started"))
	a.stopped.connect(_on.bind("stopped"))
	tree.root.add_child(a)
	await tree.create_timer(0.6).timeout
	await H.frames(tree, 3)
	_log.clear()
	a.instance_mode = AmplitudeEmitter3D.INSTANCE_MODE_SEPARATE
	tree.root.remove_child(a)
	await H.frames(tree, 6)
	if _log.has("started") or a.is_playing():
		reason = "an emitter that left the tree during a pending restart replayed: %s" % [_log]
		return false
	tree.root.add_child(a)
	await H.frames(tree, 3)
	if _log.has("started") or a.is_playing():
		reason = "re-entering the tree must not restart the stopped sound, got %s" % [_log]
		return false
	a.free()

	# Mode change during a stop fade: the stopped sound is not resurrected.
	var b := H.emitter(AmplitudeEmitter3D.INSTANCE_MODE_BLENDED, AmplitudeEmitter3D.PLAY_ON_READY)
	b.started.connect(_on.bind("b_started"))
	tree.root.add_child(b)
	await tree.create_timer(0.6).timeout
	await H.frames(tree, 3)
	_log.clear()
	b.stop(0.5)
	await H.frames(tree, 2)
	b.instance_mode = AmplitudeEmitter3D.INSTANCE_MODE_SEPARATE
	await tree.create_timer(1.0).timeout
	await H.frames(tree, 3)
	if _log.has("b_started") or b.is_playing():
		reason = "a mode change during a stop fade restarted the sound: %s" % [_log]
		return false
	b.free()
	listener.free()
	await H.frames(tree, 2)
	return true
