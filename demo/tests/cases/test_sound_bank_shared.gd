extends RefCounted
## Two nodes on the same bank each get their own "loaded". Freeing one releases only its own reference:
## the other node sees no "unloaded" and the bank stays loaded.

var reason := ""
var _counts := {}


func _count(key: String) -> void:
	_counts[key] = _counts.get(key, 0) + 1


func _node(file: String) -> AmplitudeSoundBank:
	var ref := AmplitudeSoundBankRef.new()
	ref.file = file
	var bank := AmplitudeSoundBank.new()
	bank.bank = ref
	return bank


func run(tree) -> bool:
	ProjectSettings.set_setting("amplitude_audio/engine/init_banks", PackedStringArray())
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false
	var a := _node("extra.ambank")
	var b := _node("extra.ambank")
	a.loaded.connect(_count.bind("a_loaded"))
	a.unloaded.connect(_count.bind("a_unloaded"))
	b.loaded.connect(_count.bind("b_loaded"))
	b.unloaded.connect(_count.bind("b_unloaded"))
	tree.root.add_child(a)
	tree.root.add_child(b)
	for i in 30:
		await tree.process_frame
	if _counts.get("a_loaded", 0) != 1 or _counts.get("b_loaded", 0) != 1:
		reason = "loaded counts %s (expected one each)" % [_counts]
		return false

	a.free()
	for i in 3:
		await tree.process_frame
	if _counts.get("a_unloaded", 0) != 1:
		reason = "freed node did not emit unloaded once: %s" % [_counts]
		return false
	if _counts.get("b_unloaded", 0) != 0:
		reason = "the other node got unloaded when its peer was freed: %s" % [_counts]
		return false
	if not Amplitude.is_bank_loaded("extra.ambank"):
		reason = "extra.ambank unloaded while another node still holds it"
		return false
	if not b.is_loaded():
		reason = "remaining node no longer reports its bank as loaded"
		return false
	b.free()
	return true
