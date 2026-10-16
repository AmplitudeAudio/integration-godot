extends RefCounted

var reason := ""
var _log: Array = []

const BEEP := 2000000001
const FOREST := 1659849577


func _note(what: String) -> void:
	_log.append(what)


func _note_finished(aborted: bool, what: String) -> void:
	_log.append("%s:%s" % [what, "aborted" if aborted else "finished"])


func _wait_for(tree, entry: String, timeout := 3.0) -> bool:
	var deadline := Time.get_ticks_msec() + int(timeout * 1000.0)
	while not _log.has(entry) and Time.get_ticks_msec() < deadline:
		await tree.process_frame
	return _log.has(entry)


func run(tree) -> bool:
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false
	var listener := AmplitudeListener3D.new()
	tree.root.add_child(listener)
	listener.is_default = true
	await tree.process_frame

	# play(id) gives a valid channel that ends.
	var ch: AmplitudeChannel = Amplitude.play(BEEP)
	if ch == null or not ch.is_valid():
		reason = "play(beep id) should give a valid channel"
		return false
	ch.ended.connect(_note.bind("ended"))
	if not await _wait_for(tree, "ended"):
		reason = "play(beep id): ended never fired; got %s" % [_log]
		return false

	# play(name, position) and the 2D position form.
	var named: AmplitudeChannel = Amplitude.play("beep", Vector3(1, 0, 0))
	if named == null or not named.is_valid():
		reason = "play(\"beep\", Vector3) should give a valid channel"
		return false
	var flat: AmplitudeChannel = Amplitude.play("beep", Vector2(1, 2), 0.5)
	if flat == null or not flat.is_valid():
		reason = "play(\"beep\", Vector2, gain) should give a valid channel"
		return false

	# play_on a plain Node3D, then free the node: no crash, the channel can still be stopped.
	var node := Node3D.new()
	tree.root.add_child(node)
	var sound := AmplitudeSoundObjectRef.new()
	sound.id = FOREST
	var on_node: AmplitudeChannel = Amplitude.play_on(sound, node)
	if on_node == null or not on_node.is_valid():
		reason = "play_on(forest, Node3D) should give a valid channel"
		return false
	on_node.stopped.connect(_note.bind("node_stopped"))
	node.position = Vector3(2, 0, 0)
	await tree.process_frame
	node.free()
	for i in 3:
		await tree.process_frame
	on_node.stop(0.0)
	if not await _wait_for(tree, "node_stopped"):
		reason = "play_on channel: stopped never fired after the node was freed"
		return false

	# play_on a 2D node, and a second channel on the same node shares its entity.
	var node2d := Node2D.new()
	tree.root.add_child(node2d)
	var a: AmplitudeChannel = Amplitude.play_on(BEEP, node2d)
	var b: AmplitudeChannel = Amplitude.play_on(BEEP, node2d, 0.5)
	if a == null or b == null:
		reason = "play_on(beep, Node2D) should give valid channels"
		return false
	node2d.free()
	for i in 3:
		await tree.process_frame

	# trigger_event gives a handle that finishes without abort.
	var handle: AmplitudeEventHandle = Amplitude.trigger_event("play_beep")
	if handle == null:
		reason = "trigger_event(play_beep) returned null"
		return false
	handle.finished.connect(_note_finished.bind("beep"))
	if not await _wait_for(tree, "beep:finished"):
		reason = "play_beep: expected finished(false); got %s" % [_log]
		return false

	# cancel_all_events aborts a running play_bg.
	var bg: AmplitudeEventHandle = Amplitude.trigger_event("play_bg")
	if bg == null:
		reason = "trigger_event(play_bg) returned null"
		return false
	bg.finished.connect(_note_finished.bind("bg"))
	for i in 5:
		await tree.process_frame
	Amplitude.cancel_all_events()
	if not await _wait_for(tree, "bg:aborted"):
		reason = "cancel_all_events: expected finished(true); got %s" % [_log]
		return false

	# cancel_events(node) aborts the events running on that node's entity.
	var holder := Node3D.new()
	tree.root.add_child(holder)
	var on_holder: AmplitudeEventHandle = Amplitude.trigger_event(1000296407, holder)
	if on_holder == null:
		reason = "trigger_event(play_bg, node) returned null"
		return false
	on_holder.finished.connect(_note_finished.bind("holder"))
	for i in 5:
		await tree.process_frame
	Amplitude.cancel_events(holder)
	if not await _wait_for(tree, "holder:aborted"):
		reason = "cancel_events(node): expected finished(true); got %s" % [_log]
		return false

	# An event running on a node that is freed is cancelled with it.
	var doomed := Node3D.new()
	tree.root.add_child(doomed)
	var on_doomed: AmplitudeEventHandle = Amplitude.trigger_event(1000296407, doomed)
	on_doomed.finished.connect(_note_finished.bind("doomed"))
	await tree.process_frame
	doomed.free()
	if not await _wait_for(tree, "doomed:aborted"):
		reason = "freed node: expected the event to be aborted; got %s" % [_log]
		return false

	# Under an AmplitudeEntity3D the entity node's own entity is used.
	var entity := AmplitudeEntity3D.new()
	tree.root.add_child(entity)
	var child := Node3D.new()
	entity.add_child(child)
	await tree.process_frame
	var shared: AmplitudeChannel = Amplitude.play_on(BEEP, child)
	if shared == null or not shared.is_valid():
		reason = "play_on(child of an entity) should give a valid channel"
		return false
	entity.free()
	for i in 3:
		await tree.process_frame

	holder.free()
	listener.free()
	await tree.process_frame
	return true
