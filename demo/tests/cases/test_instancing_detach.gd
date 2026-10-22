extends RefCounted

var reason := ""
const H = preload("res://tests/support_instancing.gd")


func run(tree) -> bool:
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false
	var listener := H.listener(tree)
	var first := H.emitter(AmplitudeEmitter3D.INSTANCE_MODE_BLENDED, AmplitudeEmitter3D.PLAY_ON_READY)
	first.stop_on = AmplitudeEmitter3D.STOP_ON_NONE
	var a := H.instance()
	var b := H.instance()
	tree.root.add_child(a)
	tree.root.add_child(b)
	tree.root.add_child(first)
	first.add_instance(a)
	first.add_instance(b)
	await H.frames(tree, 3)
	if first.get_bound_instance_count() != 2:
		reason = "expected 2 bound before the exit"
		return false
	var channel := first.get_channel()
	tree.root.remove_child(first)
	if not a.is_bound() == false or not b.is_bound() == false or first.get_bound_instance_count() != 0:
		reason = "the exit did not unbind the instances"
		return false
	if not channel.is_valid():
		reason = "the detached channel must keep playing"
		return false
	var second := H.emitter(AmplitudeEmitter3D.INSTANCE_MODE_BLENDED, AmplitudeEmitter3D.PLAY_ON_READY)
	tree.root.add_child(second)
	second.add_instance(a)
	second.add_instance(b)
	await H.frames(tree, 3)
	if second.get_bound_instance_count() != 2 or not a.is_bound() or not b.is_bound():
		reason = "a second emitter could not bind the released instances"
		return false
	channel.stop()
	first.free()
	second.free()
	a.free()
	b.free()
	listener.free()
	await H.frames(tree, 2)
	return true
