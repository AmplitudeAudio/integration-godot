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
	var ch: AmplitudeChannel = Amplitude._test_play(1659849577)
	if ch == null:
		reason = "_test_play returned null"
		return false
	for i in 5:
		await tree.process_frame
	Amplitude.stop()
	if ch.is_valid():
		reason = "channel still valid after Amplitude.stop()"
		return false
	ch.stop()
	ch.stop(0.5)
	ch.pause()
	ch.resume()
	ch.set_gain(0.5)
	ch.set_position(Vector3.ONE)
	ch.set_playback_position(1.0)
	if ch.get_gain() != 0.0:
		reason = "get_gain on an invalid channel should return 0"
		return false
	if ch.get_state() != AmplitudeChannel.STOPPED:
		reason = "get_state on an invalid channel should be STOPPED"
		return false
	await tree.process_frame
	listener.free()
	return true
