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
	var emitter := H.emitter(AmplitudeEmitter3D.INSTANCE_MODE_BLENDED, AmplitudeEmitter3D.PLAY_ON_READY)
	emitter.started.connect(_on.bind("started"))
	emitter.stopped.connect(_on.bind("stopped"))
	emitter.add_child(H.instance())
	emitter.add_child(H.instance())
	tree.root.add_child(emitter)
	await H.frames(tree, 3)
	if emitter.get_bound_instance_count() != 2:
		reason = "expected 2 bound before the change"
		return false
	_log.clear()
	emitter.instance_mode = AmplitudeEmitter3D.INSTANCE_MODE_SEPARATE
	await H.frames(tree, 6)
	if _log.count("stopped") != 1 or _log.count("started") != 1 or _log.find("stopped") > _log.find("started"):
		reason = "expected one stopped then one started, got %s" % [_log]
		return false
	if not emitter.is_playing() or emitter.get_bound_instance_count() != 2:
		reason = "the instances did not rebind after the mode change (%d)" % emitter.get_bound_instance_count()
		return false
	if emitter.get_channel().is_valid() == false:
		reason = "no channel after the mode change"
		return false
	emitter.free()
	listener.free()
	await H.frames(tree, 2)
	return true
