extends RefCounted

var reason := ""


func _on_bank_loaded(_file: String) -> void:
	Amplitude.stop()


func run(tree) -> bool:
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false
	Amplitude.bank_loaded.connect(_on_bank_loaded)
	Amplitude.load_bank("extra.ambank")
	for i in 10:
		await tree.process_frame
	Amplitude.bank_loaded.disconnect(_on_bank_loaded)
	if Amplitude.is_running():
		reason = "engine still running after stop() in bank_loaded handler"
		return false
	return true
