extends RefCounted

var reason := ""
var _events: Array[String] = []


func _on_started() -> void:
	_events.append("engine_started")


func _on_bank_loaded(file: String) -> void:
	_events.append("bank_loaded:" + file)


func run(tree) -> bool:
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false
	var bank := AmplitudeBank.new()
	bank.bank_path = "init.ambank"
	bank.load_on_ready = true
	tree.root.add_child(bank)
	await tree.process_frame
	Amplitude.stop()
	Amplitude.engine_started.connect(_on_started)
	Amplitude.bank_loaded.connect(_on_bank_loaded)
	var err: int = Amplitude.start()
	for i in 5:
		await tree.process_frame
	Amplitude.engine_started.disconnect(_on_started)
	Amplitude.bank_loaded.disconnect(_on_bank_loaded)
	bank.free()
	if err != OK:
		reason = "restart failed"
		return false
	var expected := ["engine_started", "bank_loaded:init.ambank"]
	if _events != expected:
		reason = "unexpected events: %s (expected exactly %s)" % [_events, expected]
		return false
	return true
