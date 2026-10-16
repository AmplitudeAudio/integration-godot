extends RefCounted
## An explicit unload() clears the node's wish for its bank: a restart does not reload it.

var reason := ""
var _loaded := 0


func _on_loaded() -> void:
	_loaded += 1


func run(tree) -> bool:
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false
	var ref := AmplitudeSoundBankRef.new()
	ref.file = "init.ambank"
	var bank := AmplitudeSoundBank.new()
	bank.bank = ref
	bank.loaded.connect(_on_loaded)
	tree.root.add_child(bank)
	await tree.process_frame
	if _loaded != 1:
		reason = "loaded fired %d time(s) before unload (expected 1)" % _loaded
		return false
	bank.unload()
	Amplitude.stop()
	if Amplitude.start() != OK:
		reason = "restart failed"
		return false
	for i in 5:
		await tree.process_frame
	bank.free()
	if _loaded != 1:
		reason = "loaded fired %d time(s) in total after unload and restart (expected 1)" % _loaded
		return false
	return true
