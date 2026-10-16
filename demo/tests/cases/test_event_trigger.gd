extends RefCounted

var reason := ""


func run(tree) -> bool:
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false
	var listener := AmplitudeListener3D.new()
	listener.is_default = true
	var event := AmplitudeEvent3D.new()
	event.event = "play_bg"
	tree.root.add_child(listener)
	tree.root.add_child(event)
	event.trigger()
	for i in 10:
		await tree.process_frame
	var triggered: bool = event.is_triggered()
	event.free()
	listener.free()
	Amplitude.stop()
	if not triggered:
		reason = "is_triggered() is false after trigger()"
		return false
	return true
