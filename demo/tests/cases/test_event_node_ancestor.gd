extends RefCounted

var reason := ""
var _finished := 0
var _aborted := 0

const PLAY_BG := 1000296407


func _on_finished(_handle: AmplitudeEventHandle, aborted: bool) -> void:
	_finished += 1
	if aborted:
		_aborted += 1


func _frames(tree, n: int) -> void:
	for i in n:
		await tree.process_frame


func _setup(tree, cancel_on: int) -> Array:
	_finished = 0
	_aborted = 0
	var entity := AmplitudeEntity3D.new()
	var event := AmplitudeEvent3D.new()
	var ref := AmplitudeEventRef.new()
	ref.id = PLAY_BG
	event.event = ref
	event.cancel_on = cancel_on
	event.finished.connect(_on_finished)
	entity.add_child(event)
	tree.root.add_child(entity)
	return [entity, event]


func run(tree) -> bool:
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false
	var listener := AmplitudeListener3D.new()
	tree.root.add_child(listener)
	listener.is_default = true

	# cancel_on = NONE: the event is detached and keeps running; the node hears nothing more.
	var pair := _setup(tree, AmplitudeEvent3D.CANCEL_ON_NONE)
	var entity: Node = pair[0]
	var event: AmplitudeEvent3D = pair[1]
	var handle: AmplitudeEventHandle = event.trigger()
	await _frames(tree, 3)
	if handle == null or not handle.is_running():
		reason = "NONE: play_bg is not running"
		return false
	if event._get_entity_owner_for_tests() != entity:
		reason = "NONE: the event does not use the ancestor entity"
		return false
	entity.remove_child(event)
	await _frames(tree, 5)
	if not handle.is_running():
		reason = "NONE: the detached event stopped when the node left the tree"
		return false
	if _finished != 0 or event.is_running():
		reason = "NONE: the node got finished=%d, or still reports running events" % _finished
		return false
	handle.cancel() # the looping event must not outlive the test
	await _frames(tree, 3)
	if _finished != 0:
		reason = "NONE: the node heard about a detached handle (finished=%d)" % _finished
		return false
	event.free()
	entity.free()

	# cancel_on = EXIT_TREE: the removal aborts the event.
	pair = _setup(tree, AmplitudeEvent3D.CANCEL_ON_EXIT_TREE)
	entity = pair[0]
	event = pair[1]
	handle = event.trigger()
	await _frames(tree, 3)
	if handle == null or not handle.is_running():
		reason = "EXIT_TREE: play_bg is not running"
		return false
	entity.remove_child(event)
	await _frames(tree, 5)
	if _finished != 1 or _aborted != 1:
		reason = "EXIT_TREE: finished=%d aborted=%d" % [_finished, _aborted]
		return false
	event.free()
	entity.free()
	listener.free()
	Amplitude.stop()
	return true
