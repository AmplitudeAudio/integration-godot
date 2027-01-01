extends RefCounted

var reason := ""
var _started := 0

const FOREST := 1659849577


func _on_started() -> void:
	_started += 1


func run(tree) -> bool:
	var listener := AmplitudeListener3D.new()
	tree.root.add_child(listener)
	listener.is_default = true
	var ref := AmplitudeSoundObjectRef.new()
	ref.id = FOREST
	var emitter := AmplitudeEmitter3D.new()
	emitter.sound = ref
	emitter.started.connect(_on_started)
	tree.root.add_child(emitter) # play_on READY with the engine stopped: deferred
	emitter.play() # a second call before the start still fires once
	if emitter.is_playing():
		reason = "playing before the engine started"
		return false
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false
	# "started" comes from the audio thread: a busy machine can need more than a few frames.
	var deadline := Time.get_ticks_msec() + 3000
	while _started < 1 and Time.get_ticks_msec() < deadline:
		await tree.process_frame
	# Time for a second one, which must not come.
	for i in 10:
		await tree.process_frame
	var playing: bool = emitter.is_playing()
	emitter.free()
	listener.free()
	if not playing:
		reason = "deferred play never started"
		return false
	if _started != 1:
		reason = "started fired %d times (expected 1)" % _started
		return false
	return true
