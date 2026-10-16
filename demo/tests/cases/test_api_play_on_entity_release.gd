extends RefCounted

# tiny_pool.config.json has game.entities = 2 and the service keeps one for the global entity, so one slot is left.
# Each play_on needs a hidden entity: the loop only works when the previous one went back to the pool after its
# channel delivered Stop (an error would be logged otherwise, failing the run).

var reason := ""
var _stopped := 0


func _on_stopped() -> void:
	_stopped += 1


func run(tree) -> bool:
	var original = ProjectSettings.get_setting("amplitude_audio/engine/config_file")
	ProjectSettings.set_setting("amplitude_audio/engine/config_file", "tiny_pool.config.amconfig")
	var err: int = Amplitude.start()
	ProjectSettings.set_setting("amplitude_audio/engine/config_file", original)
	if err != OK:
		reason = "start() failed with the tiny pool config"
		return false
	for i in 4:
		var node := Node3D.new()
		tree.root.add_child(node)
		var ch: AmplitudeChannel = Amplitude.play_on(2000000001, node)
		if ch == null:
			reason = "play_on #%d returned null" % i
			return false
		ch.stopped.connect(_on_stopped)
		var deadline := Time.get_ticks_msec() + 3000
		while _stopped <= i and Time.get_ticks_msec() < deadline:
			await tree.process_frame
		if _stopped <= i:
			reason = "play_on #%d never stopped" % i
			return false
		# One more frame: the entity goes back to the pool when the deferred release is drained.
		await tree.process_frame
		await tree.process_frame
		node.free()
	return true
