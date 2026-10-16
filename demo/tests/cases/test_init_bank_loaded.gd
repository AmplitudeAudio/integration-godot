extends RefCounted

var reason := ""


func run(tree) -> bool:
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false
	if not Amplitude.is_bank_loaded("init.ambank"):
		reason = "init.ambank is not loaded"
		return false
	return true
