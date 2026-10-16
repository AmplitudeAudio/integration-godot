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
	b.is_default = true
	if a.is_default:
		reason = "A is still default after B became default"
		return false
	if not b.is_default:
		reason = "B lost its default flag"
		return false
	await tree.process_frame
	b.free() # freeing the default listener must not crash
	await tree.process_frame
	a.is_default = false
	a.is_default = true
	await tree.process_frame
	if not a.is_default:
		reason = "A should be default again"
		return false
	if a.directivity != 0.0 or a.directivity_sharpness != 1.0:
		reason = "unexpected listener directivity defaults"
		return false
	Amplitude.stop() # removing a default listener on shutdown
	await tree.process_frame
	a.free()
	return true
