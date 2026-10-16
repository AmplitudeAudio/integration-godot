extends RefCounted

var reason := ""


func run(tree) -> bool:
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false
	if Amplitude.load_bank("init.ambank") != OK:
		reason = "second load_bank failed"
		return false
	Amplitude.unload_bank("init.ambank")
	if not Amplitude.is_bank_loaded("init.ambank"):
		reason = "bank unloaded after a single unload despite two references"
		return false
	Amplitude.unload_bank("nope.ambank")
	await tree.process_frame
	return true
