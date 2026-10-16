extends RefCounted

var reason := ""


func run(tree) -> bool:
	var original = ProjectSettings.get_setting("amplitude_audio/project/build_path")
	ProjectSettings.set_setting("amplitude_audio/project/build_path", "res://does_not_exist")
	print("EXPECT_ERRORS_BEGIN")
	var err: int = Amplitude.start()
	print("EXPECT_ERRORS_END")
	if err == OK:
		reason = "start() should fail with a missing build path"
		return false
	if Amplitude.is_running():
		reason = "engine running after failed start"
		return false
	ProjectSettings.set_setting("amplitude_audio/project/build_path", original)
	if Amplitude.start() != OK:
		reason = "start() failed after restoring the build path"
		return false
	await tree.process_frame
	return Amplitude.is_running()
