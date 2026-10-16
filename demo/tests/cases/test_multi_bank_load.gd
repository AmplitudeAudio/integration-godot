extends RefCounted
## Banks requested while another load batch is in flight must be queued, not loaded concurrently;
## unloading a bank that is still loading must be deferred. No engine error may be printed.

var reason := ""
var _loaded: Array[String] = []
var _unloaded: Array[String] = []


func _on_loaded(file: String) -> void:
	_loaded.append(file)


func _on_unloaded(file: String) -> void:
	_unloaded.append(file)


func run(tree) -> bool:
	ProjectSettings.set_setting("amplitude_audio/engine/init_banks", PackedStringArray())
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false
	Amplitude.bank_loaded.connect(_on_loaded)
	Amplitude.bank_unloaded.connect(_on_unloaded)

	# Same frame: init is loading, extra is queued behind it, then dropped while still pending.
	if Amplitude.load_bank("init.ambank") != OK:
		reason = "load init failed"
		return false
	if Amplitude.load_bank("extra.ambank") != OK:
		reason = "load extra failed"
		return false
	Amplitude.unload_bank("extra.ambank")
	if Amplitude.is_bank_loaded("extra.ambank"):
		reason = "extra reported loaded right after unload"
		return false

	for i in 30:
		await tree.process_frame
	if not Amplitude.is_bank_loaded("init.ambank"):
		reason = "init.ambank not loaded"
		return false
	if Amplitude.is_bank_loaded("extra.ambank"):
		reason = "extra.ambank should have been dropped"
		return false
	if "extra.ambank" in _loaded or "extra.ambank" in _unloaded:
		reason = "extra.ambank signalled although it never reached Loaded"
		return false

	# Both banks in the same frame, both kept.
	if Amplitude.load_bank("extra.ambank") != OK:
		reason = "second load of extra failed"
		return false
	for i in 30:
		await tree.process_frame
	if not Amplitude.is_bank_loaded("extra.ambank"):
		reason = "extra.ambank not loaded"
		return false
	if not Amplitude.is_bank_loaded("init.ambank"):
		reason = "init.ambank lost"
		return false
	return true
