extends RefCounted

var reason := ""


func run(tree) -> bool:
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false
	var a := AmplitudeListener3D.new()
	var b := AmplitudeListener2D.new()
	tree.root.add_child(a)
	tree.root.add_child(b)
	a.is_default = true
	await tree.process_frame
	a.is_default = false
	b.is_default = true
	await tree.process_frame
	a.is_default = true
	Amplitude.stop() # removing a default listener on shutdown
	await tree.process_frame
	a.free()
	b.free()
	return true
