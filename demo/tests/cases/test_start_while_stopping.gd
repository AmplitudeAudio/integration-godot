extends RefCounted

var reason := ""
var _result := -1


func _on_stopping() -> void:
	_result = Amplitude.start()


func run(tree) -> bool:
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false
	Amplitude.engine_stopping.connect(_on_stopping)
	Amplitude.stop()
	Amplitude.engine_stopping.disconnect(_on_stopping)
	if _result != ERR_BUSY:
		reason = "start() during engine_stopping returned %d, expected ERR_BUSY" % _result
		return false
	if Amplitude.is_running():
		reason = "engine running after stop"
		return false
	await tree.process_frame
	return true
