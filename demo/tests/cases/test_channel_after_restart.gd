extends RefCounted

var reason := ""
var _signals := 0
var _stopped := 0


func run(tree) -> bool:
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false
	var listener := AmplitudeListener3D.new()
	tree.root.add_child(listener)
	listener.is_default = true
	await tree.process_frame
	var ch: AmplitudeChannel = Amplitude.play(1659849577)
	if ch == null:
		reason = "play returned null"
		return false
	for sig in ["began", "ended", "paused", "resumed", "looped"]:
		ch.connect(sig, func(): _signals += 1)
	ch.stopped.connect(func(): _stopped += 1)
	for i in 5:
		await tree.process_frame
	_signals = 0
	_stopped = 0
	Amplitude.stop()
	if _stopped != 1:
		reason = "channel emitted 'stopped' %d times at engine stop (expected 1)" % _stopped
		return false
	if Amplitude.start() != OK:
		reason = "restart failed"
		return false
	if ch.is_valid():
		reason = "old channel valid after restart"
		return false
	print("EXPECT_WARNINGS_BEGIN 1")
	ch.stop()
	print("EXPECT_WARNINGS_END")
	for i in 10:
		await tree.process_frame
	if _signals != 0 or _stopped != 1:
		reason = "old channel emitted %d signals / %d stopped after restart" % [_signals, _stopped]
		return false
	Amplitude.stop()
	await tree.process_frame
	listener.free()
	return true
