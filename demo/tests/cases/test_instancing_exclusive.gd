extends RefCounted

var reason := ""
const H = preload("res://tests/support_instancing.gd")


func run(tree) -> bool:
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false
	var listener := H.listener(tree)
	var shared := H.instance()
	tree.root.add_child(shared)
	var first := H.emitter(AmplitudeEmitter3D.INSTANCE_MODE_BLENDED, AmplitudeEmitter3D.PLAY_ON_READY)
	var second := H.emitter(AmplitudeEmitter3D.INSTANCE_MODE_BLENDED, AmplitudeEmitter3D.PLAY_ON_READY)
	tree.root.add_child(first)
	tree.root.add_child(second)
	first.add_instance(shared)
	second.add_instance(shared)
	await H.frames(tree, 4)
	var total: int = first.get_bound_instance_count() + second.get_bound_instance_count()
	if total != 1 or not shared.is_bound():
		reason = "an instance listed by two emitters must bind once: %d + %d" % [first.get_bound_instance_count(), second.get_bound_instance_count()]
		return false
	var owner_is_first: bool = first.get_bound_instance_count() == 1
	var loser: AmplitudeEmitter3D = second if owner_is_first else first
	var winner: AmplitudeEmitter3D = first if owner_is_first else second
	# The winner lets go: the other emitter picks the instance up.
	winner.remove_instance(shared)
	await H.frames(tree, 3)
	if winner.get_bound_instance_count() != 0 or loser.get_bound_instance_count() != 1 or not shared.is_bound():
		reason = "the instance did not move to the other emitter"
		return false
	first.free()
	second.free()
	shared.free()
	listener.free()
	await H.frames(tree, 2)
	return true
