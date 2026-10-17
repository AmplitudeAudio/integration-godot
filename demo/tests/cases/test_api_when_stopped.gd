extends RefCounted

var reason := ""


func run(tree) -> bool:
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false
	Amplitude.stop()
	if Amplitude.is_running():
		reason = "still running after stop"
		return false
	if Amplitude.load_bank("init.ambank") != ERR_UNCONFIGURED:
		reason = "load_bank should return ERR_UNCONFIGURED when stopped"
		return false
	if Amplitude.is_bank_loaded("init.ambank"):
		reason = "is_bank_loaded should be false when stopped"
		return false
	# One warning per method and per stopped period; the warnings re-arm at the next start.
	for round in 2:
		print("EXPECT_WARNINGS_BEGIN 4")
		var ch = Amplitude.play("beep")
		var ev = Amplitude.trigger_event("play_beep")
		Amplitude.cancel_all_events()
		var gain := Amplitude.get_bus_gain(1)
		print("EXPECT_WARNINGS_END")
		if ch != null or ev != null or gain != 0.0:
			reason = "stopped-engine calls must return null / 0"
			return false
		print("EXPECT_WARNINGS_BEGIN 0")
		Amplitude.play("beep")
		Amplitude.trigger_event("play_beep")
		Amplitude.cancel_all_events()
		Amplitude.get_bus_gain(1)
		print("EXPECT_WARNINGS_END")
		if round == 0:
			if Amplitude.start() != OK:
				reason = "restart failed"
				return false
			Amplitude.stop()
	Amplitude.set_master_gain(0.5)
	Amplitude.set_mute(true)
	Amplitude.pause(true)
	Amplitude.stop_all()
	await tree.process_frame
	return true
