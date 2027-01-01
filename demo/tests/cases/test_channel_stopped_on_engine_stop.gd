extends RefCounted

# A playing channel reports "stopped" exactly once when the engine stops, so `await ch.stopped` completes; an emitter
# forwarding that channel emits its own "stopped" exactly once (not twice), and still replays after a restart.

var reason := ""
var _emitter_stopped := 0
var _emitter_started := 0
var _awaited := false

const FOREST := 1659849577


func _wait_stopped(ch: AmplitudeChannel) -> void:
	await ch.stopped
	_awaited = true


func _on_emitter_stopped() -> void:
	_emitter_stopped += 1


func _on_emitter_started() -> void:
	_emitter_started += 1


## "started" comes from the audio thread: a busy machine can need more than a few frames.
func _wait_started(tree, n: int) -> void:
	var deadline := Time.get_ticks_msec() + 3000
	while _emitter_started < n and Time.get_ticks_msec() < deadline:
		await tree.process_frame


func run(tree) -> bool:
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false
	var listener := AmplitudeListener3D.new()
	tree.root.add_child(listener)
	listener.is_default = true
	await tree.process_frame

	var ch: AmplitudeChannel = Amplitude.play(FOREST)
	if ch == null:
		reason = "play returned null"
		return false
	_wait_stopped(ch)

	var ref := AmplitudeSoundObjectRef.new()
	ref.id = FOREST
	var emitter := AmplitudeEmitter3D.new()
	emitter.sound = ref
	emitter.stopped.connect(_on_emitter_stopped)
	emitter.started.connect(_on_emitter_started)
	tree.root.add_child(emitter)
	await _wait_started(tree, 1)
	if not emitter.is_playing() or _emitter_started != 1:
		reason = "emitter did not start"
		return false

	Amplitude.stop()
	await tree.process_frame
	if not _awaited:
		reason = "await ch.stopped did not complete after Amplitude.stop()"
		return false
	if _emitter_stopped != 1:
		reason = "emitter emitted 'stopped' %d times at engine stop (expected 1)" % _emitter_stopped
		return false

	# The emitter was playing: it plays again after the restart.
	if Amplitude.start() != OK:
		reason = "restart failed"
		return false
	await _wait_started(tree, 2)
	if not emitter.is_playing() or _emitter_started != 2:
		reason = "emitter did not replay after the restart (started %d times)" % _emitter_started
		return false
	emitter.free()
	listener.free()
	return true
