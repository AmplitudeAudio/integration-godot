extends RefCounted

var reason := ""
var _started := 0
var _banks: Array[String] = []


func _on_started() -> void:
	_started += 1


func _on_bank_loaded(file: String) -> void:
	_banks.append(file)


func run(tree) -> bool:
	Amplitude.engine_started.connect(_on_started)
	Amplitude.bank_loaded.connect(_on_bank_loaded)
	var err: int = Amplitude.start()
	Amplitude.engine_started.disconnect(_on_started)
	if err != OK:
		Amplitude.bank_loaded.disconnect(_on_bank_loaded)
		reason = "start() failed"
		return false
	await tree.process_frame
	Amplitude.bank_loaded.disconnect(_on_bank_loaded)
	if _started != 1:
		reason = "engine_started emitted %d times, expected 1" % _started
		return false
	if not _banks.has("init.ambank"):
		reason = "bank_loaded(init.ambank) was not emitted"
		return false
	return true
