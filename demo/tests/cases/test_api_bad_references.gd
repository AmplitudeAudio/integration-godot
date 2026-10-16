extends RefCounted

var reason := ""


func run(tree) -> bool:
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false
	await tree.process_frame

	# Each bad input returns null / 0 and logs exactly one error.
	print("EXPECT_ERRORS_BEGIN 1")
	var ch = Amplitude.play("nope")
	print("EXPECT_ERRORS_END")
	if ch != null:
		reason = "play(\"nope\") should return null"
		return false

	print("EXPECT_ERRORS_BEGIN 1")
	var handle = Amplitude.trigger_event(424242)
	print("EXPECT_ERRORS_END")
	if handle != null:
		reason = "trigger_event(424242) should return null"
		return false

	print("EXPECT_ERRORS_BEGIN 1")
	Amplitude.set_rtpc("nope", 1.0)
	print("EXPECT_ERRORS_END")

	print("EXPECT_ERRORS_BEGIN 1")
	var gain := Amplitude.get_bus_gain(Vector2())
	print("EXPECT_ERRORS_END")
	if gain != 0.0:
		reason = "get_bus_gain(Vector2()) should return 0"
		return false

	# More bad inputs, one error each.
	print("EXPECT_ERRORS_BEGIN 1")
	var negative = Amplitude.play(-5)
	print("EXPECT_ERRORS_END")
	if negative != null:
		reason = "play(-5) should return null"
		return false

	print("EXPECT_ERRORS_BEGIN 1")
	var bad_position = Amplitude.play(2000000001, "left")
	print("EXPECT_ERRORS_END")
	if bad_position != null:
		reason = "play(id, \"left\") should return null"
		return false

	print("EXPECT_ERRORS_BEGIN 1")
	var no_node = Amplitude.play_on(2000000001, null)
	print("EXPECT_ERRORS_END")
	if no_node != null:
		reason = "play_on(id, null) should return null"
		return false

	print("EXPECT_ERRORS_BEGIN 1")
	Amplitude.cancel_events(null)
	print("EXPECT_ERRORS_END")

	print("EXPECT_ERRORS_BEGIN 1")
	Amplitude.set_switch_state(2000000004, "zzz")
	print("EXPECT_ERRORS_END")

	print("EXPECT_ERRORS_BEGIN 1")
	Amplitude.set_switch_state(2000000004, 3.5)
	print("EXPECT_ERRORS_END")

	print("EXPECT_ERRORS_BEGIN 1")
	var state := Amplitude.get_switch_state("nope")
	print("EXPECT_ERRORS_END")
	if state != 0:
		reason = "get_switch_state(\"nope\") should return 0"
		return false

	print("EXPECT_ERRORS_BEGIN 1")
	var unset := Amplitude.get_rtpc(AmplitudeRtpcRef.new())
	print("EXPECT_ERRORS_END")
	if unset != 0.0:
		reason = "get_rtpc(unset ref) should return 0"
		return false

	# A name-only reference warns once (push_warning) on its first resolve, then stays quiet. The harness does
	# not count warnings: this block asserts that neither resolve logs an ERROR, and the warning text is checked by
	# eye in the run output ("is resolved by name").
	var by_name := AmplitudeEventRef.new()
	by_name.name = "play_bg"
	print("EXPECT_ERRORS_BEGIN 0")
	var first = Amplitude.trigger_event(by_name)
	var second = Amplitude.trigger_event(by_name)
	print("EXPECT_ERRORS_END")
	if first == null or second == null:
		reason = "trigger_event(name-only ref) should work"
		return false
	Amplitude.cancel_all_events()

	# Resolving while the engine is stopped gives a warning, not an error.
	Amplitude.stop()
	print("EXPECT_ERRORS_BEGIN 0")
	var stopped_play = Amplitude.play(2000000001)
	var stopped_event = Amplitude.trigger_event(2000000002)
	Amplitude.set_rtpc(2000000003, 1.0)
	var stopped_gain := Amplitude.get_bus_gain(2)
	print("EXPECT_ERRORS_END")
	if stopped_play != null or stopped_event != null or stopped_gain != 0.0:
		reason = "API calls while stopped should return null / 0"
		return false
	await tree.process_frame
	return true
