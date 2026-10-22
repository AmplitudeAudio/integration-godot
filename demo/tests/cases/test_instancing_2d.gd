extends RefCounted

var reason := ""
const FOREST := 1659849577


func run(tree) -> bool:
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false
	var listener := AmplitudeListener2D.new()
	tree.root.add_child(listener)
	listener.is_default = true
	var emitter := AmplitudeEmitter2D.new()
	var s := AmplitudeSoundObjectRef.new()
	s.id = FOREST
	emitter.sound = s
	emitter.instance_mode = AmplitudeEmitter2D.INSTANCE_MODE_SEPARATE
	var a := AmplitudeSoundInstance2D.new()
	a.position = Vector2(10, 5)
	emitter.add_child(a)
	tree.root.add_child(emitter)
	for i in 4:
		await tree.process_frame
	if emitter.get_bound_instance_count() != 1 or not a.is_bound():
		reason = "the 2D instance did not bind (%d)" % emitter.get_bound_instance_count()
		return false
	a.visible = false
	for i in 3:
		await tree.process_frame
	if emitter.get_bound_instance_count() != 0:
		reason = "a hidden 2D instance stayed bound"
		return false
	emitter.free()
	listener.free()
	await tree.process_frame
	return true
