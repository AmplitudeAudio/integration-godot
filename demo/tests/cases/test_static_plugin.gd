extends RefCounted
## The normal build links no plugin. tests/static_plugin/run.sh builds one in, sets AMPLITUDE_EXPECT_STATIC_PLUGIN and
## runs this case again.

var reason := ""

const PLUGIN := "godot_test_static"


func run(tree) -> bool:
	var expected := OS.get_environment("AMPLITUDE_EXPECT_STATIC_PLUGIN") == "1"
	# Twice: the plugin has to be registered again by every session.
	for session in 2:
		if Amplitude.is_plugin_registered(PLUGIN):
			reason = "no plugin is registered while the engine is stopped"
			return false
		if Amplitude.start() != OK:
			reason = "start() failed"
			return false
		if Amplitude.is_plugin_registered(PLUGIN) != expected:
			reason = "session %s: is_plugin_registered(\"%s\") should be %s" % [session, PLUGIN, expected]
			return false
		if Amplitude.is_plugin_registered("no_such_plugin"):
			reason = "an unknown plugin should not be registered"
			return false
		await tree.process_frame
		Amplitude.stop()
	return true
