extends RefCounted

var reason := ""
const H = preload("res://tests/support_instancing.gd")


func run(tree) -> bool:
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false
	var listener := H.listener(tree)
	var emitter := H.emitter(AmplitudeEmitter3D.INSTANCE_MODE_SEPARATE, AmplitudeEmitter3D.PLAY_ON_READY)
	var a := H.instance()
	var b := H.instance()
	emitter.add_child(a)
	emitter.add_child(b)
	tree.root.add_child(emitter)
	await H.frames(tree, 3)
	if emitter.get_bound_instance_count() != 2:
		reason = "expected 2 bound before the engine stop"
		return false
	Amplitude.stop()
	await H.frames(tree, 3)
	if emitter.get_bound_instance_count() != 0 or a.is_bound() or b.is_bound():
		reason = "instances stay bound while the engine is stopped"
		return false
	if Amplitude.start() != OK:
		reason = "restart failed"
		return false
	await H.frames(tree, 10)
	if not emitter.is_playing():
		reason = "the emitter did not replay"
		return false
	if emitter.get_bound_instance_count() != 2 or not a.is_bound() or not b.is_bound():
		reason = "instances did not rebind after the restart (%d)" % emitter.get_bound_instance_count()
		return false
	var stats: Dictionary = Amplitude._get_spatial_stats_for_tests()
	if stats.targets < 2:
		reason = "the separate instances are not spatial targets again: %s" % [stats]
		return false
	emitter.free()
	listener.free()
	await H.frames(tree, 2)
	return true
