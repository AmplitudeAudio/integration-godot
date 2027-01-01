extends RefCounted

var reason := ""
var _stopped := 0

const FOREST := 1659849577
const LOOP_ENTITY := 2000000007
const TEST_RTPC := 2000000003


func _wait_seconds(tree, seconds: float) -> void:
	var deadline := Time.get_ticks_msec() + int(seconds * 1000.0)
	while Time.get_ticks_msec() < deadline:
		await tree.process_frame


func _check_channel(tree, units_per_meter: float) -> bool:
	Amplitude.stop()
	ProjectSettings.set_setting("amplitude_audio/engine/units_per_meter", units_per_meter)
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false
	var listener := AmplitudeListener3D.new()
	tree.root.add_child(listener)
	listener.is_default = true
	await tree.process_frame

	var point := Vector3(1, 2, 3)
	var channel: AmplitudeChannel = Amplitude.play(FOREST, point)
	if channel == null:
		reason = "play(forest) returned null"
		return false
	_stopped = 0
	channel.stopped.connect(func() -> void: _stopped += 1)
	await _wait_seconds(tree, 0.5)
	var seconds := channel.get_playback_position()
	if seconds < 0.1 or seconds > 5.0:
		reason = "get_playback_position should be in seconds and follow playback, got %s after 0.5 s" % seconds
		return false
	if not channel.get_position().is_equal_approx(point):
		reason = "get_position should return %s at %s units per metre, got %s" % [point, units_per_meter, channel.get_position()]
		return false

	channel.stop(0.0)
	var deadline := Time.get_ticks_msec() + 2000
	while _stopped == 0 and Time.get_ticks_msec() < deadline:
		await tree.process_frame
	# Queries stay quiet on an ended channel: the harness checks that the block holds no warning.
	print("EXPECT_WARNINGS_BEGIN 0")
	var ended := [channel.get_playback_position(), channel.get_position()]
	print("EXPECT_WARNINGS_END")
	if ended != [0.0, Vector3.ZERO]:
		reason = "an ended channel should report zero positions"
		return false
	listener.free()
	return true


# A World-scope sound stays where it was played; an Entity-scope one follows its node. get_position() says where it is heard.
func _check_moving_node(tree) -> bool:
	var from := Vector3(1, 2, 3)
	var to := Vector3(10, 20, 30)
	var node := Node3D.new()
	tree.root.add_child(node)
	node.position = from
	var world: AmplitudeChannel = Amplitude.play_on(FOREST, node)
	var entity: AmplitudeChannel = Amplitude.play_on(LOOP_ENTITY, node)
	await _wait_seconds(tree, 0.1)
	node.position = to
	await _wait_seconds(tree, 0.1)
	if not world.get_position().is_equal_approx(from) or not entity.get_position().is_equal_approx(to):
		reason = "after the node moved, expected World scope at %s and Entity scope at %s, got %s and %s" % [from, to, world.get_position(), entity.get_position()]
		return false
	world.set_position(Vector3(4, 5, 6))
	entity.set_position(Vector3(4, 5, 6))
	await _wait_seconds(tree, 0.1)
	if not world.get_position().is_equal_approx(Vector3(4, 5, 6)) or not entity.get_position().is_equal_approx(to):
		reason = "set_position should move the World-scope sound only, got %s and %s" % [world.get_position(), entity.get_position()]
		return false
	world.stop()
	entity.stop()
	node.free()
	return true


func run(tree) -> bool:
	for units_per_meter in [1.0, 100.0]:
		if not await _check_channel(tree, units_per_meter):
			return false
	if not await _check_moving_node(tree):
		return false

	if Amplitude.is_bus_muted("voices"):
		reason = "voices should not start muted"
		return false
	Amplitude.set_bus_mute("voices", true)
	if not Amplitude.is_bus_muted("voices"):
		reason = "is_bus_muted should be true after set_bus_mute(true)"
		return false
	Amplitude.set_bus_mute("voices", false)
	if Amplitude.is_bus_muted("voices"):
		reason = "is_bus_muted should be false after set_bus_mute(false)"
		return false

	# The final gain is the bus asset's 0.75, times the script's gain, times the parents; the script's gain stays apart.
	var before := Amplitude.get_bus_final_gain("environment")
	Amplitude.set_bus_gain("master", 0.5)
	await _wait_seconds(tree, 0.2)
	var after := Amplitude.get_bus_final_gain("environment")
	if absf(before - 0.75) > 0.01 or absf(after - 0.375) > 0.01:
		reason = "get_bus_final_gain should go from 0.75 to 0.375 with the master bus at 0.5, got %s and %s" % [before, after]
		return false
	if not is_equal_approx(Amplitude.get_bus_gain("environment"), 1.0):
		reason = "get_bus_gain should not follow the parent bus, got %s" % Amplitude.get_bus_gain("environment")
		return false
	Amplitude.set_bus_gain("master", 1.0)

	var limits := [Amplitude.get_rtpc_min(TEST_RTPC), Amplitude.get_rtpc_max(TEST_RTPC), Amplitude.get_rtpc_default("test_rtpc")]
	if limits != [0.0, 100.0, 50.0]:
		reason = "test_rtpc should report min 0, max 100 and default 50, got %s" % [limits]
		return false
	return true
