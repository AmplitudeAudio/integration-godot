extends RefCounted

var reason := ""
var _loaded := false


func _frames(tree, n: int) -> void:
	for i in n:
		await tree.process_frame


func _on_bank_loaded(file: String) -> void:
	if file == "extra.ambank":
		_loaded = true


func run(tree) -> bool:
	# The effect lives in extra.ambank, which is not an init bank: it is unresolved at start.
	var env := AmplitudeEnvironment3D.new()
	var effect := AmplitudeEffectRef.new()
	effect.id = 2000000011
	env.effect = effect
	tree.root.add_child(env)
	# The environment is added before the engine starts, so the (single) warning comes from start().
	print("EXPECT_WARNINGS_BEGIN 1")
	if Amplitude.start() != OK:
		print("EXPECT_WARNINGS_END")
		reason = "start() failed"
		return false
	await _frames(tree, 2)
	print("EXPECT_WARNINGS_END")
	if not env.is_valid():
		reason = "the environment is not valid"
		return false
	if env._get_spatial_state_for_tests().effect_id != 0:
		reason = "the effect is applied before its bank loaded"
		return false
	Amplitude.bank_loaded.connect(_on_bank_loaded)
	var extra := AmplitudeSoundBankRef.new()
	extra.file = "extra.ambank"
	# No warning or error may follow the load.
	print("EXPECT_WARNINGS_BEGIN 0")
	if Amplitude.load_bank(extra) != OK:
		print("EXPECT_WARNINGS_END")
		reason = "load_bank failed"
		return false
	for i in 30:
		if _loaded:
			break
		await tree.process_frame
	await _frames(tree, 2)
	print("EXPECT_WARNINGS_END")
	Amplitude.bank_loaded.disconnect(_on_bank_loaded)
	if not _loaded:
		reason = "extra.ambank never loaded"
		return false
	if env._get_spatial_state_for_tests().effect_id != 2000000011:
		reason = "the effect was not applied after its bank loaded (effect_id=%s)" % env._get_spatial_state_for_tests().effect_id
		return false
	env.free()
	await _frames(tree, 2)
	return true
