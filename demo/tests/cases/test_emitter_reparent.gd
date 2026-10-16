extends RefCounted

var reason := ""
var _started := 0

const FOREST := 1659849577


func _on_started() -> void:
	_started += 1


func _frames(tree, n: int) -> void:
	for i in n:
		await tree.process_frame


func run(tree) -> bool:
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false
	var listener := AmplitudeListener3D.new()
	tree.root.add_child(listener)
	listener.is_default = true
	var holder_a := Node3D.new()
	var holder_b := Node3D.new()
	tree.root.add_child(holder_a)
	tree.root.add_child(holder_b)
	var e := AmplitudeEmitter3D.new()
	var ref := AmplitudeSoundObjectRef.new()
	ref.id = FOREST
	e.sound = ref
	e.started.connect(_on_started)
	holder_a.add_child(e)
	var deadline := Time.get_ticks_msec() + 2000
	while _started < 1 and Time.get_ticks_msec() < deadline:
		await tree.process_frame
	var channel: AmplitudeChannel = e.get_channel()
	if channel == null or _started != 1:
		reason = "emitter did not start (started=%d, playing=%s)" % [_started, e.is_playing()]
		e.free()
		holder_a.free()
		holder_b.free()
		listener.free()
		return false

	holder_a.remove_child(e)
	holder_b.add_child(e)
	await _frames(tree, 10)
	if channel.get_state() != AmplitudeChannel.STOPPED:
		reason = "channel not stopped after the reparent"
		return false
	if e.is_playing() or _started != 1:
		reason = "READY emitter replayed after the reparent (started=%d)" % _started
		return false

	e.free()
	holder_a.free()
	holder_b.free()
	listener.free()
	return true
