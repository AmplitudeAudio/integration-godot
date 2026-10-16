extends RefCounted

var reason := ""

const PLAY_BG := 1000296407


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
	tree.root.add_child(event)
	var handle: AmplitudeEventHandle = event.trigger()
	for i in 3:
		await tree.process_frame
	if handle == null or not handle.is_running():
		reason = "play_bg is not running before the node is freed"
		return false
	event.free() # cancel_on = EXIT_TREE (default)
	for i in 3:
		await tree.process_frame
	var running: bool = handle.is_running()
	listener.free()
	Amplitude.stop()
	if running:
		reason = "the event is still running 3 frames after the node was freed"
		return false
	return true
