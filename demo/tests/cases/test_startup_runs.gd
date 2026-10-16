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
	var expected_kind := "package" if FileAccess.file_exists("res://amplitude/build.ampk") else "loose"
	if Amplitude.get_file_system_kind() != expected_kind:
		reason = "unexpected file system kind: %s (expected %s)" % [Amplitude.get_file_system_kind(), expected_kind]
		return false
	return true
