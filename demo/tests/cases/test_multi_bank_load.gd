extends RefCounted
## Banks requested while another load batch is in flight must be queued, not loaded concurrently;
## unloading a bank that is still loading must be deferred. Banks are passed as a reference or a
## file name. A res:// bank is rejected with one error and nothing is loaded.
## No engine error may be printed outside the EXPECT_ERRORS markers.

var reason := ""
var _loaded: Array[String] = []
var _unloaded: Array[String] = []


func _on_loaded(file: String) -> void:
	_loaded.append(file)


func _on_unloaded(file: String) -> void:
	_unloaded.append(file)


func _bank(file: String) -> AmplitudeSoundBankRef:
	var ref := AmplitudeSoundBankRef.new()
	ref.file = file
	return ref


func run(tree) -> bool:
	ProjectSettings.set_setting("amplitude_audio/engine/init_banks", PackedStringArray())
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false
	Amplitude.bank_loaded.connect(_on_loaded)
	Amplitude.bank_unloaded.connect(_on_unloaded)

	# Same frame: init (by name) is loading, extra (by reference) is queued behind it, then dropped while still pending.
	if Amplitude.load_bank("init.ambank") != OK:
		reason = "load init failed"
		return false
	var extra := _bank("extra.ambank")
	if Amplitude.load_bank(extra) != OK:
		reason = "load extra failed"
		return false
	Amplitude.unload_bank(extra)
	if Amplitude.is_bank_loaded(extra):
		reason = "extra reported loaded right after unload"
		return false

	for i in 30:
		await tree.process_frame
	if not Amplitude.is_bank_loaded("init.ambank"):
		reason = "init.ambank not loaded"
		return false
	if Amplitude.is_bank_loaded(extra):
		reason = "extra.ambank should have been dropped"
		return false
	if "extra.ambank" in _loaded or "extra.ambank" in _unloaded:
		reason = "extra.ambank signalled although it never reached Loaded"
		return false

	# Both banks in the same frame, both kept.
	if Amplitude.load_bank(extra) != OK:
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

	# A res:// bank is refused by the API with one error.
	print("EXPECT_ERRORS_BEGIN 1")
	var api_err: int = Amplitude.load_bank(_bank("res://extra.ambank"))
	print("EXPECT_ERRORS_END")
	if api_err == OK:
		reason = "load_bank accepted a res:// bank"
		return false

	# A node with a res:// bank is refused with one error on enter tree, and nothing is loaded.
	print("EXPECT_ERRORS_BEGIN 1")
	var node := AmplitudeSoundBank.new()
	node.bank = _bank("res://extra.ambank")
	tree.root.add_child(node)
	await tree.process_frame
	print("EXPECT_ERRORS_END")
	var node_loaded := node.is_loaded()
	node.free()
	if node_loaded:
		reason = "node reported a res:// bank as loaded"
		return false
	return true
