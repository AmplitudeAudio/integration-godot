extends RefCounted

var reason := ""

const TEST_RTPC := 2000000003
const TEST_SWITCH := 2000000004


## The demo RTPC has fade settings (attack 1 s, release 0.5 s): get_rtpc follows the SDK's faded value, so poll it.
func _wait_rtpc(tree, target: float, timeout := 3.0) -> bool:
	var deadline := Time.get_ticks_msec() + int(timeout * 1000.0)
	while absf(Amplitude.get_rtpc(TEST_RTPC) - target) > 0.5 and Time.get_ticks_msec() < deadline:
		await tree.process_frame
	return absf(Amplitude.get_rtpc(TEST_RTPC) - target) <= 0.5


func _wait_bus(tree, bus, target: float, timeout := 3.0) -> bool:
	var deadline := Time.get_ticks_msec() + int(timeout * 1000.0)
	while absf(Amplitude.get_bus_gain(bus) - target) > 0.05 and Time.get_ticks_msec() < deadline:
		await tree.process_frame
	return absf(Amplitude.get_bus_gain(bus) - target) <= 0.05


func run(tree) -> bool:
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false
	await tree.process_frame

	Amplitude.set_rtpc(TEST_RTPC, 75.0)
	if not await _wait_rtpc(tree, 75.0):
		reason = "get_rtpc should return 75, got %s" % Amplitude.get_rtpc(TEST_RTPC)
		return false
	Amplitude.reset_rtpc("test_rtpc")
	if not await _wait_rtpc(tree, 50.0):
		reason = "reset_rtpc should return to the default 50, got %s" % Amplitude.get_rtpc(TEST_RTPC)
		return false

	Amplitude.set_switch_state(TEST_SWITCH, "b")
	if Amplitude.get_switch_state(TEST_SWITCH) != 2:
		reason = "get_switch_state should return state id 2 after \"b\", got %s" % Amplitude.get_switch_state(TEST_SWITCH)
		return false
	Amplitude.set_switch_state(TEST_SWITCH, 1)
	if Amplitude.get_switch_state(TEST_SWITCH) != 1:
		reason = "get_switch_state should return state id 1 after id 1"
		return false

	Amplitude.set_bus_gain(2, 0.5)
	if not is_equal_approx(Amplitude.get_bus_gain(2), 0.5):
		reason = "get_bus_gain should return 0.5, got %s" % Amplitude.get_bus_gain(2)
		return false

	Amplitude.set_bus_mute("voices", true)
	Amplitude.set_bus_mute("voices", false)

	Amplitude.fade_bus(2, 1.0, 0.1)
	if not await _wait_bus(tree, 2, 1.0):
		reason = "fade_bus(2, 1.0, 0.1) should reach ~1.0 after 0.3 s, got %s" % Amplitude.get_bus_gain(2)
		return false
	return true
