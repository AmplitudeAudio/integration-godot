extends RefCounted

var reason := ""


func run(tree) -> bool:
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false
	if Amplitude.has_listener():
		reason = "has_listener() true with no listener"
		return false
	var l := AmplitudeListener3D.new()
	tree.root.add_child(l)
	await tree.process_frame
	if not Amplitude.has_listener():
		reason = "has_listener() false with a listener"
		return false
	l.free()
	await tree.process_frame
	if Amplitude.has_listener():
		reason = "has_listener() true after the listener was freed"
		return false
	Amplitude.stop()
	return true
