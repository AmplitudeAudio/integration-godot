extends RefCounted

var reason := ""
var skipped := false


func run(tree) -> bool:
	if not FileAccess.file_exists("res://amplitude/build.ampk"):
		skipped = true
		return true
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false
	if Amplitude.get_file_system_kind() != "package":
		reason = "unexpected file system kind: %s" % Amplitude.get_file_system_kind()
		return false
	if not Amplitude.is_bank_loaded("init.ambank"):
		reason = "init.ambank is not loaded"
		return false
	for i in 30:
		await tree.process_frame
	if not Amplitude.is_running():
		reason = "engine stopped while ticking"
		return false
	return true
