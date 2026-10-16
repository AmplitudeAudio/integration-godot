extends RefCounted

var reason := ""
var _events: Array[String] = []
var _handler_state_ok := true


func _on_started() -> void:
	_events.append("engine_started")


func _on_bank_loaded(file: String) -> void:
	_events.append("bank_loaded:" + file)
	# Handlers must observe a running engine with the bank already usable.
	if not Amplitude.is_running() or not Amplitude.is_bank_loaded(file):
		_handler_state_ok = false


func run(tree) -> bool:
	Amplitude.engine_started.connect(_on_started)
	Amplitude.bank_loaded.connect(_on_bank_loaded)
	var err: int = Amplitude.start()
	await tree.process_frame
	Amplitude.engine_started.disconnect(_on_started)
	Amplitude.bank_loaded.disconnect(_on_bank_loaded)
	if err != OK:
		reason = "start() failed"
		return false
	if not _handler_state_ok:
		reason = "bank_loaded handler saw is_running()/is_bank_loaded() false"
		return false
	var expected := ["engine_started", "bank_loaded:init.ambank"]
	if _events != expected:
		reason = "unexpected event order: %s (expected engine_started then bank_loaded)" % [_events]
		return false
	return true
