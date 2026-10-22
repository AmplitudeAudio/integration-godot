extends RefCounted

var reason := ""
var _stopped := 0


func _wait_stopped(tree, ch: AmplitudeChannel) -> bool:
	var deadline := Time.get_ticks_msec() + 2000
	while _stopped < 1 and Time.get_ticks_msec() < deadline:
		await tree.process_frame
	return _stopped >= 1


func _check_stale(ch: AmplitudeChannel, when: String) -> bool:
	if ch.is_valid():
		reason = "ended channel still valid %s" % when
		return false
	if ch.get_state() != AmplitudeChannel.STOPPED:
		reason = "ended channel state is not STOPPED %s" % when
		return false
	return true


func run(tree) -> bool:
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false
	var listener := AmplitudeListener3D.new()
	tree.root.add_child(listener)
	listener.is_default = true
	await tree.process_frame
	var ch: AmplitudeChannel = Amplitude.play(2000000001)
	if ch == null:
		reason = "play returned null"
		return false
	ch.stopped.connect(func(): _stopped += 1)
	if not await _wait_stopped(tree, ch):
		reason = "timeout waiting for stopped"
		return false
	if not _check_stale(ch, "after stopped"):
		return false
	# Recycle pooled channel slots, then re-check.
	for i in 6:
		Amplitude.play(2000000001)
		await tree.process_frame
	var deadline := Time.get_ticks_msec() + 600
	while Time.get_ticks_msec() < deadline:
		await tree.process_frame
	if not _check_stale(ch, "after slot reuse"):
		return false
	print("EXPECT_WARNINGS_BEGIN 1")
	ch.stop() # warns, must not error
	print("EXPECT_WARNINGS_END")
	Amplitude.stop()
	await tree.process_frame
	listener.free()
	return true
