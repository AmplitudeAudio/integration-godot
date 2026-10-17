extends RefCounted

var reason := ""
var _triggered := 0
var _finished := 0
var _aborted := 0
var _last_handle: AmplitudeEventHandle = null

const PLAY_BEEP := 2000000002
const PLAY_BG := 1000296407


func _event_ref(id: int) -> AmplitudeEventRef:
	var ref := AmplitudeEventRef.new()
	ref.id = id
	return ref


func _on_triggered(handle: AmplitudeEventHandle) -> void:
	_triggered += 1
	_last_handle = handle


func _on_finished(_handle: AmplitudeEventHandle, aborted: bool) -> void:
	_finished += 1
	if aborted:
		_aborted += 1


var _handle_finished := 0
var _handle_aborted := 0


func _on_handle_finished(aborted: bool) -> void:
	_handle_finished += 1
	if aborted:
		_handle_aborted += 1


func _reset() -> void:
	_triggered = 0
	_finished = 0
	_aborted = 0
	_last_handle = null


func _make(id: int) -> AmplitudeEvent3D:
	var e := AmplitudeEvent3D.new()
	e.event = _event_ref(id)
	e.triggered.connect(_on_triggered)
	e.finished.connect(_on_finished)
	return e


func _frames(tree, n: int) -> void:
	for i in n:
		await tree.process_frame


func _wait_finished(tree, seconds: float) -> void:
	var deadline := Time.get_ticks_msec() + int(seconds * 1000.0)
	while _finished == 0 and Time.get_ticks_msec() < deadline:
		await tree.process_frame


func run(tree) -> bool:
	var listener := AmplitudeListener3D.new()
	tree.root.add_child(listener)
	listener.is_default = true

	# A deferred trigger before start() fires exactly once after the start.
	var deferred := _make(PLAY_BEEP)
	tree.root.add_child(deferred)
	var pending_handle: AmplitudeEventHandle = deferred.trigger()
	if pending_handle == null:
		reason = "deferred trigger() returned null"
		return false
	if pending_handle.is_running() or deferred.is_running():
		reason = "running before the engine started"
		return false
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false
	await _wait_finished(tree, 2.0)
	if _triggered != 1 or _finished != 1 or _aborted != 0:
		reason = "deferred: triggered=%d finished=%d aborted=%d" % [_triggered, _finished, _aborted]
		return false
	if _last_handle != pending_handle:
		reason = "the triggered handle is not the pending handle"
		return false
	await _frames(tree, 5)
	if _triggered != 1 or _finished != 1:
		reason = "deferred trigger fired again"
		return false
	deferred.free()
	Amplitude.stop()

	# cancel() on a pending handle: finished(true), and the event never runs.
	_reset()
	var cancelled := _make(PLAY_BEEP)
	tree.root.add_child(cancelled)
	var handle: AmplitudeEventHandle = cancelled.trigger()
	handle.cancel()
	if _finished != 1 or _aborted != 1:
		reason = "pending cancel: finished=%d aborted=%d" % [_finished, _aborted]
		return false
	if Amplitude.start() != OK:
		reason = "start() failed (2)"
		return false
	await _frames(tree, 10)
	if _triggered != 0 or _finished != 1 or cancelled.is_running():
		reason = "cancelled pending event ran: triggered=%d finished=%d" % [_triggered, _finished]
		return false
	cancelled.free()

	# trigger_on = READY: triggered once, then finished(false) within 2 s.
	_reset()
	var ready_event := _make(PLAY_BEEP)
	ready_event.trigger_on = AmplitudeEvent3D.TRIGGER_ON_READY
	tree.root.add_child(ready_event)
	if _triggered != 1:
		reason = "READY: triggered=%d right after add_child" % _triggered
		return false
	if not ready_event.is_running():
		reason = "READY: not running after trigger"
		return false
	await _wait_finished(tree, 2.0)
	if _finished != 1 or _aborted != 0:
		reason = "READY: finished=%d aborted=%d" % [_finished, _aborted]
		return false
	if ready_event.is_running():
		reason = "READY: still running after finished"
		return false
	ready_event.free()

	# trigger() again keeps earlier instances; cancel_all() aborts them all.
	_reset()
	var multi := _make(PLAY_BG)
	tree.root.add_child(multi)
	var first: AmplitudeEventHandle = multi.trigger()
	var second: AmplitudeEventHandle = multi.trigger()
	await _frames(tree, 3)
	if first == null or second == null or not first.is_running() or not second.is_running():
		reason = "two triggers did not both run"
		return false
	multi.cancel_all()
	await _frames(tree, 3)
	if _finished != 2 or _aborted != 2 or multi.is_running():
		reason = "cancel_all: finished=%d aborted=%d running=%s" % [_finished, _aborted, multi.is_running()]
		return false

	# Engine stop: exactly one finished(true) on the handle and one on the node, no re-trigger on restart.
	_reset()
	_handle_finished = 0
	_handle_aborted = 0
	var stopped_handle: AmplitudeEventHandle = multi.trigger()
	stopped_handle.finished.connect(_on_handle_finished)
	await _frames(tree, 3)
	Amplitude.stop()
	if _finished != 1 or _aborted != 1:
		reason = "engine stop (node): finished=%d aborted=%d" % [_finished, _aborted]
		return false
	if _handle_finished != 1 or _handle_aborted != 1:
		reason = "engine stop (handle): finished=%d aborted=%d" % [_handle_finished, _handle_aborted]
		return false
	if Amplitude.start() != OK:
		reason = "restart failed"
		return false
	await _frames(tree, 10)
	if _triggered != 1 or _finished != 1 or multi.is_running():
		reason = "event triggered again after restart: triggered=%d finished=%d" % [_triggered, _finished]
		return false

	# cancel_on = NONE on a private entity: the SDK cannot keep the event after its entity is removed.
	_reset()
	multi.cancel_on = AmplitudeEvent3D.CANCEL_ON_NONE
	var kept: AmplitudeEventHandle = multi.trigger()
	await _frames(tree, 3)
	tree.root.remove_child(multi)
	await _frames(tree, 3)
	if kept == null or _finished != 1 or _aborted != 1:
		reason = "private-entity event not cancelled after the node left the tree: finished=%d aborted=%d" % [_finished, _aborted]
		return false
	multi.free()

	# 2D nodes use the same API.
	_reset()
	var flat := AmplitudeEvent2D.new()
	flat.event = _event_ref(PLAY_BEEP)
	flat.depth = 1.0
	flat.triggered.connect(_on_triggered)
	flat.finished.connect(_on_finished)
	flat.trigger_on = AmplitudeEvent2D.TRIGGER_ON_ENTER_TREE
	tree.root.add_child(flat)
	if flat._get_entity_owner_for_tests() != flat:
		reason = "2D: the running event does not use the node's private entity"
		return false
	await _wait_finished(tree, 2.0)
	if _triggered != 1 or _finished != 1 or _aborted != 0:
		reason = "2D: triggered=%d finished=%d aborted=%d" % [_triggered, _finished, _aborted]
		return false
	if flat._get_entity_owner_for_tests() != null:
		reason = "2D: the private entity was not released after the event finished"
		return false
	var entity_2d := AmplitudeEntity2D.new()
	var child_2d := AmplitudeEvent2D.new()
	child_2d.event = _event_ref(PLAY_BG)
	entity_2d.add_child(child_2d)
	tree.root.add_child(entity_2d)
	var under_entity: AmplitudeEventHandle = child_2d.trigger()
	if child_2d._get_entity_owner_for_tests() != entity_2d:
		reason = "2D: the event does not use the ancestor entity"
		return false
	under_entity.cancel()
	await _frames(tree, 5)
	entity_2d.free()
	flat.free()

	listener.free()
	Amplitude.stop()
	return true
