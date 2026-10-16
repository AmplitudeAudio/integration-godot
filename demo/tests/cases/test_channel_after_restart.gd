extends RefCounted

var reason := ""
var _signals := 0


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
	for sig in ["began", "ended", "stopped", "paused", "resumed", "looped"]:
		ch.connect(sig, func(): _signals += 1)
	for i in 5:
		await tree.process_frame
	_signals = 0
	Amplitude.stop()
	if Amplitude.start() != OK:
		reason = "restart failed"
		return false
	if ch.is_valid():
		reason = "old channel valid after restart"
		return false
	ch.stop()
	for i in 10:
		await tree.process_frame
	if _signals != 0:
		reason = "old channel emitted %d signals after restart" % _signals
		return false
	Amplitude.stop()
	await tree.process_frame
	listener.free()
	return true
