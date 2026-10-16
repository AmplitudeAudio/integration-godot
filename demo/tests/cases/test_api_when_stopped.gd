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
	Amplitude.set_master_gain(0.5)
	Amplitude.set_mute(true)
	Amplitude.pause(true)
	Amplitude.stop_all()
	await tree.process_frame
	return true
