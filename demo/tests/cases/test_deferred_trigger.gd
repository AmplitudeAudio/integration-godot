extends RefCounted

var reason := ""
var _fired := 0


func _on_triggered(_name: String) -> void:
	_fired += 1


func run(tree) -> bool:
	var listener := AmplitudeListener3D.new()
	var event := AmplitudeEvent3D.new()
	event.event = "play_bg"
	event.event_triggered.connect(_on_triggered)
	tree.root.add_child(listener)
	tree.root.add_child(event)
	event.trigger() # engine not running yet: deferred
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false
	for i in 5:
		await tree.process_frame
	var triggered: bool = event.is_triggered()
	event.free()
	listener.free()
	if not triggered:
		reason = "deferred trigger never became active"
		return false
	if _fired != 1:
		reason = "event_triggered fired %d times (expected 1)" % _fired
		return false
	return true
