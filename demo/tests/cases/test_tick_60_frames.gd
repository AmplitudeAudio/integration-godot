extends RefCounted

var reason := ""


func run(tree) -> bool:
	# Autoloads are instantiated when running with -s, so AmplitudeRuntime drives the tick.
	var runtime = tree.root.get_node_or_null("AmplitudeRuntime")
	if runtime == null or not runtime.is_processing():
		reason = "AmplitudeRuntime autoload is missing or not processing"
		return false
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false
	# A freshly loaded bank only becomes ready through the per-frame tick.
	Amplitude.unload_bank("init.ambank")
	if Amplitude.load_bank("init.ambank") != OK:
		reason = "reloading init.ambank failed"
		return false
	var became_ready := false
	for i in 60:
		await tree.process_frame
		became_ready = became_ready or Amplitude.is_bank_loaded("init.ambank")
	if not became_ready:
		reason = "bank never finished loading: the runtime is not ticking"
		return false
	if not Amplitude.is_running():
		reason = "engine stopped while ticking"
		return false
	return true
