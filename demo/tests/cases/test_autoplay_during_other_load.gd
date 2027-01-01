extends RefCounted
## A sound or an event that has already played is loaded: one that starts by itself does not wait for another bank.

const BEEP := 2000000001

var reason := ""
var _triggered := 0


func _on_triggered(_handle: AmplitudeEventHandle) -> void:
	_triggered += 1


func _make_nodes() -> Array[Node]:
	var nodes: Array[Node] = []
	for type: Variant in [AmplitudeEmitter2D, AmplitudeEmitter3D]:
		var emitter: Node = type.new()
		emitter.sound = AmplitudeSoundObjectRef.new()
		emitter.sound.id = BEEP
		nodes.append(emitter)
	for type: Variant in [AmplitudeEvent2D, AmplitudeEvent3D]:
		var event: Node = type.new()
		event.event = AmplitudeEventRef.new()
		event.event.name = "play_beep"
		event.trigger_on = AmplitudeEvent3D.TRIGGER_ON_READY
		event.triggered.connect(_on_triggered)
		nodes.append(event)
	return nodes


func run(tree) -> bool:
	var listener := AmplitudeListener3D.new()
	tree.root.add_child(listener)
	listener.is_default = true
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false
	for loading: bool in [false, true]:
		if loading and Amplitude.load_bank("slow.ambank") != OK:
			reason = "load_bank() failed"
			break
		_triggered = 0
		var nodes := _make_nodes()
		for node in nodes:
			tree.root.add_child(node)
		# The slow bank is not in yet: it takes more than this frame.
		if loading and Amplitude.is_bank_loaded("slow.ambank"):
			reason = "the slow bank was loaded at once"
		elif not nodes[0].is_playing() or not nodes[1].is_playing():
			reason = "an emitter waited (another bank loading: %s)" % loading
		elif _triggered != 2:
			reason = "%d of 2 events triggered (another bank loading: %s)" % [_triggered, loading]
		for node in nodes:
			node.free()
		if not reason.is_empty():
			break
	for frame in 600:
		await tree.process_frame
		if Amplitude.is_bank_loaded("slow.ambank"):
			break
	listener.free()
	return reason.is_empty()
