extends RefCounted

var reason := ""


func run(tree) -> bool:
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false
	await tree.process_frame
	if not Amplitude.is_running():
		reason = "not running after start"
		return false
	if Amplitude.get_file_system_kind() != "loose":
		reason = "unexpected file system kind: %s" % Amplitude.get_file_system_kind()
		return false
	return true
