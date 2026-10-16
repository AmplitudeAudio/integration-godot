extends RefCounted

var reason := ""


func run(tree) -> bool:
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false
	var listener := AmplitudeListener3D.new()
	tree.root.add_child(listener)
	listener.is_default = true
	await tree.process_frame
	# Drop every reference to the channel right away: its callbacks fire later, after it is freed.
	if Amplitude._test_play(2000000001) == null:
		reason = "_test_play returned null"
		return false
	var waited := 0.0
	while waited < 2.0:
		await tree.process_frame
		waited += 1.0 / 60.0
	Amplitude.stop()
	await tree.process_frame
	listener.free()
	return true
