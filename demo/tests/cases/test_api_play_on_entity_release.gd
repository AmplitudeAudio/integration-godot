extends RefCounted

# tiny_pool.config.json has game.entities = 2 and the service keeps one for the global entity, so one slot is left.
# Every hidden entity must go back to the pool even when the script drops its channel / event handle, or the next
# play fails with an "entity pool is exhausted" error (which fails the run).

var reason := ""

const BEEP := 2000000001
const BEEP_ENTITY := 2000000005
const PLAY_BEEP := 2000000002


func _settle(tree, frames := 3) -> void:
	for i in frames:
		await tree.process_frame


func _wait_seconds(tree, seconds: float) -> void:
	var deadline := Time.get_ticks_msec() + int(seconds * 1000.0)
	while Time.get_ticks_msec() < deadline:
		await tree.process_frame


func _start_tiny() -> bool:
	var original = ProjectSettings.get_setting("amplitude_audio/engine/config_file")
	ProjectSettings.set_setting("amplitude_audio/engine/config_file", "tiny_pool.config.amconfig")
	var err: int = Amplitude.start()
	ProjectSettings.set_setting("amplitude_audio/engine/config_file", original)
	return err == OK


func run(tree) -> bool:
	if not _start_tiny():
		reason = "start() failed with the tiny pool config"
		return false
	var listener := AmplitudeListener3D.new()
	tree.root.add_child(listener)
	listener.is_default = true
	await tree.process_frame

	# 1. A dropped channel handle: the entity is released when the beep ends. Repeat on different nodes.
	for i in 3:
		var node := Node3D.new()
		tree.root.add_child(node)
		Amplitude.play_on(BEEP, node)  # return value discarded
		await _wait_seconds(tree, 0.6)
		node.free()
	if Amplitude.play_on(BEEP, listener) == null:
		reason = "play_on after dropped handles returned null"
		return false
	await _wait_seconds(tree, 0.6)

	# 2. A dropped event handle on a node: the entity is released once the event and its sound are over.
	for i in 3:
		var node := Node3D.new()
		tree.root.add_child(node)
		Amplitude.trigger_event(PLAY_BEEP, node)  # return value discarded
		await _wait_seconds(tree, 0.6)
		node.free()
	if Amplitude.play_on(BEEP, listener) == null:
		reason = "play_on after dropped event handles returned null"
		return false
	await _wait_seconds(tree, 0.6)

	# 3. A node freed in the same frame as an Entity-scope play_on: the entity outlives the node until the sound ends
	# (no recycled slot under a playing voice), then it goes back to the pool.
	var doomed := Node3D.new()
	tree.root.add_child(doomed)
	var ch: AmplitudeChannel = Amplitude.play_on(BEEP_ENTITY, doomed)
	if ch == null:
		reason = "play_on(beep_entity) returned null"
		return false
	doomed.free()
	await _wait_seconds(tree, 0.8)
	var after := Node3D.new()
	tree.root.add_child(after)
	if Amplitude.play_on(BEEP_ENTITY, after) == null:
		reason = "play_on after the orphaned entity ended returned null"
		return false
	await _wait_seconds(tree, 0.8)
	after.free()

	# 4. Positioned plays use a temporary entity that also goes back.
	for i in 3:
		Amplitude.play(BEEP_ENTITY, Vector3(i, 0, 0))
		await _wait_seconds(tree, 0.6)
	if Amplitude.play(BEEP_ENTITY, Vector3(9, 0, 0)) == null:
		reason = "positioned play after earlier ones returned null"
		return false
	await _wait_seconds(tree, 0.6)
	listener.free()
	return true
