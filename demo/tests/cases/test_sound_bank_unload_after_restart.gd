extends RefCounted
## After a restart, a node's unload() releases exactly its own reference: a second holder keeps the bank loaded.

var reason := ""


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
	var first := _node("extra.ambank")
	var second := _node("extra.ambank")
	tree.root.add_child(first)
	tree.root.add_child(second)
	for i in 30:
		await tree.process_frame

	Amplitude.stop()
	if Amplitude.start() != OK:
		reason = "restart failed"
		return false
	for i in 30:
		await tree.process_frame
	if not first.is_loaded() or not second.is_loaded():
		reason = "nodes did not reload their bank after the restart"
		return false

	first.unload()
	for i in 5:
		await tree.process_frame
	if first.is_loaded():
		reason = "unloaded node still reports its bank as loaded"
		return false
	if not Amplitude.is_bank_loaded("extra.ambank"):
		reason = "unload() after a restart over-released: the second holder lost extra.ambank"
		return false
	second.free()
	first.free()
	for i in 5:
		await tree.process_frame
	if Amplitude.is_bank_loaded("extra.ambank"):
		reason = "extra.ambank stayed loaded after its last holder was freed"
		return false
	return true
