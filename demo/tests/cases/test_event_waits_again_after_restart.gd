extends RefCounted
## An event that left the tree while it waited for a bank still triggers when it comes back after an engine restart.

var reason := ""
var _triggered := 0


func _on_triggered(_handle: AmplitudeEventHandle) -> void:
	_triggered += 1


func run(tree) -> bool:
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false
	for type: Variant in [AmplitudeEvent2D, AmplitudeEvent3D]:
		_triggered = 0
		var bank := AmplitudeSoundBank.new()
		bank.bank = AmplitudeSoundBankRef.new()
		bank.bank.file = "slow.ambank"
		tree.root.add_child(bank)
		var event: Node = type.new()
		event.event = AmplitudeEventRef.new()
		event.event.name = "play_slow_forest"
		event.trigger_on = AmplitudeEvent3D.TRIGGER_ON_ENTER_TREE
		event.triggered.connect(_on_triggered)
		tree.root.add_child(event)
		tree.root.remove_child(event)
		Amplitude.stop()
		Amplitude.start()
		tree.root.add_child(event)
		for frame in 600:
			await tree.process_frame
			if bank.is_loaded():
				break
		for frame in 3:
			await tree.process_frame
		event.free()
		bank.free()
		for frame in 5:
			await tree.process_frame
		if _triggered == 0:
			reason = "the event never triggered (%s)" % type
			return false
	return true
