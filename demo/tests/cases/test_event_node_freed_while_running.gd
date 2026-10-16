extends RefCounted

var reason := ""
var _finished := 0
var _aborted := 0

const PLAY_BG := 1000296407


func _on_finished(_handle: AmplitudeEventHandle, aborted: bool) -> void:
	_finished += 1
	if aborted:
		_aborted += 1


func run(tree) -> bool:
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false
	var listener := AmplitudeListener3D.new()
	tree.root.add_child(listener)
	listener.is_default = true
	var ref := AmplitudeEventRef.new()
	ref.id = PLAY_BG
	var event := AmplitudeEvent3D.new()
	event.event = ref
	event.finished.connect(_on_finished)
	tree.root.add_child(event)
	var handle: AmplitudeEventHandle = event.trigger()
	for i in 3:
		await tree.process_frame
	if handle == null or not handle.is_running():
		reason = "play_bg is not running before the node is freed"
		return false
	# Free through the signal-less path: the node is gone, so watch the handle itself.
	var handle_finished := [0, 0]
	handle.finished.connect(func(aborted: bool):
		handle_finished[0] += 1
		if aborted:
			handle_finished[1] += 1)
	event.free() # cancel_on = EXIT_TREE (default)
	for i in 3:
		await tree.process_frame
	listener.free()
	Amplitude.stop()
	if handle_finished[0] != 1 or handle_finished[1] != 1:
		reason = "the handle reported finished=%d aborted=%d within 3 frames of the node being freed" % [handle_finished[0], handle_finished[1]]
		return false
	return true
