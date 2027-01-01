extends RefCounted

# A pending trigger / play posts its deferred run on engine start. When the engine is stopped and started again in
# the same frame the first posted task is dropped with the queue: the pending work must still fire exactly once.

var reason := ""
var _triggered := 0
var _started := 0

const PLAY_BEEP := 2000000002
const BEEP := 2000000001


func _on_triggered(_handle) -> void:
	_triggered += 1


func _on_started() -> void:
	_started += 1


func _frames(tree, n: int) -> void:
	for i in n:
		await tree.process_frame


func run(tree) -> bool:
	var listener := AmplitudeListener3D.new()
	tree.root.add_child(listener)
	listener.is_default = true

	var event_ref := AmplitudeEventRef.new()
	event_ref.id = PLAY_BEEP
	var sound_ref := AmplitudeSoundObjectRef.new()
	sound_ref.id = BEEP

	var event3 := AmplitudeEvent3D.new()
	event3.event = event_ref
	event3.triggered.connect(_on_triggered)
	tree.root.add_child(event3)
	var event2 := AmplitudeEvent2D.new()
	event2.event = event_ref
	event2.triggered.connect(_on_triggered)
	tree.root.add_child(event2)
	var emitter := AmplitudeEmitter3D.new()
	emitter.sound = sound_ref
	emitter.play_on = AmplitudeEmitter3D.PLAY_ON_NONE
	emitter.started.connect(_on_started)
	tree.root.add_child(emitter)

	# The engine is stopped: both calls stay pending.
	event3.trigger()
	event2.trigger()
	emitter.play()

	if Amplitude.start() != OK:
		reason = "first start() failed"
		return false
	Amplitude.stop()
	if Amplitude.start() != OK:
		reason = "second start() failed"
		return false
	# "started" comes from the audio thread: a busy machine can need more than a few frames.
	var deadline := Time.get_ticks_msec() + 3000
	while _started < 1 and Time.get_ticks_msec() < deadline:
		await tree.process_frame
	# Time for a second one, which must not come.
	await _frames(tree, 10)
	if _triggered != 2:
		reason = "triggered fired %d times (expected 2: one per event node)" % _triggered
		return false
	if _started != 1:
		reason = "emitter started fired %d times (expected 1)" % _started
		return false
	event3.free()
	event2.free()
	emitter.free()
	listener.free()
	return true
