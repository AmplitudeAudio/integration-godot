extends RefCounted

var reason := ""


func run(tree) -> bool:
	var original = ProjectSettings.get_setting("amplitude_audio/engine/config_file")
	ProjectSettings.set_setting("amplitude_audio/engine/config_file", "missing.amconfig")
	print("EXPECT_ERRORS_BEGIN")
	var err: int = Amplitude.start()
	print("EXPECT_ERRORS_END")
	if err == OK:
		reason = "start() should fail with a missing config file"
		return false
	if Amplitude.is_running():
		reason = "engine running after failed start"
		return false
	ProjectSettings.set_setting("amplitude_audio/engine/config_file", original)
	if Amplitude.start() != OK:
		reason = "start() failed after restoring the config file"
		return false
	await tree.process_frame
	if not Amplitude.is_bank_loaded("init.ambank"):
		reason = "init.ambank not loaded after recovery"
		return false
	return true
