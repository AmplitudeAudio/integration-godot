extends RefCounted

var reason := ""
var _events: Array[String] = []


func _on_started() -> void:
	Amplitude.unload_bank("init.ambank")


func _on_bank_loaded(file: String) -> void:
	_events.append("bank_loaded:" + file)


func _on_bank_unloaded(file: String) -> void:
	_events.append("bank_unloaded:" + file)


func run(tree) -> bool:
	Amplitude.engine_started.connect(_on_started)
	Amplitude.bank_loaded.connect(_on_bank_loaded)
	Amplitude.bank_unloaded.connect(_on_bank_unloaded)
	var err: int = Amplitude.start()
	for i in 5:
		await tree.process_frame
	Amplitude.engine_started.disconnect(_on_started)
	Amplitude.bank_loaded.disconnect(_on_bank_loaded)
	Amplitude.bank_unloaded.disconnect(_on_bank_unloaded)
	if err != OK:
		reason = "start() failed"
		return false
	if "bank_loaded:init.ambank" in _events or "bank_unloaded:init.ambank" in _events:
		reason = "unexpected signals for init bank unloaded during start: %s" % [_events]
		return false
	return true
