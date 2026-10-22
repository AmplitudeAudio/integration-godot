extends RefCounted
## load() while the engine is stopped is deferred: the bank loads at the next start, and "loaded" fires once.

var reason := ""
var _loaded := 0


func _on_loaded() -> void:
	_loaded += 1


func run(tree) -> bool:
	var ref := AmplitudeSoundBankRef.new()
	ref.file = "init.ambank"
	var bank := AmplitudeSoundBank.new()
	bank.bank = ref
	bank.load_on = AmplitudeSoundBank.LOAD_ON_NONE
	bank.loaded.connect(_on_loaded)
	tree.root.add_child(bank)
	await tree.process_frame
	print("EXPECT_WARNINGS_BEGIN 1")
	bank.load()
	print("EXPECT_WARNINGS_END")
	if bank.is_loaded():
		reason = "bank reported loaded while the engine is stopped"
		return false
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false
	for i in 5:
		await tree.process_frame
	bank.free()
	if _loaded != 1:
		reason = "loaded fired %d time(s) (expected 1)" % _loaded
		return false
	return true
