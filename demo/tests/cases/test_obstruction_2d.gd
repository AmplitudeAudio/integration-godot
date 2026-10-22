extends RefCounted

var reason := ""
const H = preload("res://tests/support_obstruction.gd")


func run(tree) -> bool:
	var original = ProjectSettings.get_setting("amplitude_audio/engine/units_per_meter")
	ProjectSettings.set_setting("amplitude_audio/engine/units_per_meter", 100.0)
	var err: int = Amplitude.start()
	ProjectSettings.set_setting("amplitude_audio/engine/units_per_meter", original)
	if err != OK:
		reason = "start() failed"
		return false
	var listener := AmplitudeListener2D.new()
	listener.is_default = true
	tree.root.add_child(listener)
	var emitter := AmplitudeEmitter2D.new()
	var s := AmplitudeSoundObjectRef.new()
	s.id = H.LOOP_ENTITY
	emitter.sound = s
	emitter.obstruction_mode = AmplitudeEmitter2D.OBSTRUCTION_MODE_SINGLE_RAY
	tree.root.add_child(emitter)
	emitter.global_position = Vector2(0, -1000)
	var wall := StaticBody2D.new()
	var shape := CollisionShape2D.new()
	var rect := RectangleShape2D.new()
	rect.size = Vector2(2000, 50)
	shape.shape = rect
	wall.add_child(shape)
	tree.root.add_child(wall)
	wall.global_position = Vector2(0, -500)
	await H.physics_then_process(tree, 2, 20)
	if H.obstruction(emitter) <= 0.0:
		reason = "2D emitter behind a 2D wall: obstruction %s" % H.obstruction(emitter)
		return false
	wall.free()
	emitter.free()
	listener.free()
	await H.frames(tree, 2)
	return true
