extends RefCounted

# tiny_pool.config.amconfig: game.entities = 2, one slot is the global entity, one is left for nodes.
# Emitters take their private entity only while playing, so idle emitters cost nothing and a slot
# is free again once the channel delivered Stop. Any ERROR line fails the run.

var reason := ""
var _stopped := 0

const BEEP := 2000000001


func _on_stopped() -> void:
	_stopped += 1


func _make(tree) -> AmplitudeEmitter3D:
	var e := AmplitudeEmitter3D.new()
	var ref := AmplitudeSoundObjectRef.new()
	ref.id = BEEP
	e.sound = ref
	e.play_on = AmplitudeEmitter3D.PLAY_ON_NONE
	e.stopped.connect(_on_stopped)
	tree.root.add_child(e)
	return e


func _wait_stopped(tree, n: int) -> bool:
	var deadline := Time.get_ticks_msec() + 3000
	while _stopped < n and Time.get_ticks_msec() < deadline:
		await tree.process_frame
	return _stopped >= n


func run(tree) -> bool:
	var original = ProjectSettings.get_setting("amplitude_audio/engine/config_file")
	ProjectSettings.set_setting("amplitude_audio/engine/config_file", "tiny_pool.config.amconfig")
	var err: int = Amplitude.start()
	ProjectSettings.set_setting("amplitude_audio/engine/config_file", original)
	if err != OK:
		reason = "start() failed with the tiny pool config"
		return false
	var listener := AmplitudeListener3D.new()
	tree.root.add_child(listener)
	listener.is_default = true
	var first := _make(tree)
	var second := _make(tree)
	for i in 3:
		await tree.process_frame
	first.play()
	if not await _wait_stopped(tree, 1):
		reason = "first beep never stopped"
		return false
	for i in 3:
		await tree.process_frame
	second.play()
	if not await _wait_stopped(tree, 2):
		reason = "second beep never stopped (slot not released?)"
		return false
	first.free()
	second.free()
	listener.free()
	return true
