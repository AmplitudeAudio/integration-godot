extends RefCounted

var reason := ""
var _stopping_count := 0


func _on_stopping() -> void:
	_stopping_count += 1


func run(tree) -> bool:
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false
	Amplitude.engine_stopping.connect(_on_stopping)
	Amplitude.stop()
	Amplitude.stop()
	Amplitude.engine_stopping.disconnect(_on_stopping)
	if _stopping_count != 1:
		reason = "engine_stopping emitted %d times, expected 1" % _stopping_count
		return false
	await tree.process_frame
	return true
