extends RefCounted
## Nodes that play or trigger by themselves wait for the bank that enters the tree with them. It loads in the background,
## and this one takes a while: its 10 MB recording is not streamed.

const SLOW_FOREST := 2000000021
const RESTARTS := 30

var reason := ""
var _triggered := 0


func _on_triggered(_handle: AmplitudeEventHandle) -> void:
	_triggered += 1


func _make_scene() -> Node:
	var scene := Node.new()
	var bank := AmplitudeSoundBank.new()
	bank.bank = AmplitudeSoundBankRef.new()
	bank.bank.file = "slow.ambank"
	scene.add_child(bank)
	for type: Variant in [AmplitudeEmitter2D, AmplitudeEmitter3D]:
		for play_on: int in [AmplitudeEmitter3D.PLAY_ON_ENTER_TREE, AmplitudeEmitter3D.PLAY_ON_READY]:
			var emitter: Node = type.new()
			emitter.sound = AmplitudeSoundObjectRef.new()
			emitter.sound.id = SLOW_FOREST
			emitter.play_on = play_on
			scene.add_child(emitter)
	for type: Variant in [AmplitudeEvent2D, AmplitudeEvent3D]:
		for trigger_on: int in [AmplitudeEvent3D.TRIGGER_ON_ENTER_TREE, AmplitudeEvent3D.TRIGGER_ON_READY]:
			var event: Node = type.new()
			event.event = AmplitudeEventRef.new()
			event.event.name = "play_slow_forest"
			event.trigger_on = trigger_on
			event.triggered.connect(_on_triggered)
			scene.add_child(event)
	return scene


func run(tree) -> bool:
	var listener := AmplitudeListener3D.new()
	tree.root.add_child(listener)
	listener.is_default = true
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false
	var scene := _make_scene()
	tree.root.add_child(scene)
	await _wait_for_bank(tree, scene)
	_check(scene, 4, "at first")
	# After a restart, the nodes that played start again, and the events do not. Each one is a new race with the bank.
	for restart in RESTARTS:
		if not reason.is_empty():
			break
		Amplitude.stop()
		_triggered = 0
		Amplitude.start()
		await _wait_for_bank(tree, scene)
		_check(scene, 0, "after restart %d" % restart)
	scene.free()
	listener.free()
	return reason.is_empty()


func _check(scene: Node, triggers: int, when: String) -> void:
	var silent := 0
	for node in scene.get_children():
		if (node is AmplitudeEmitter2D or node is AmplitudeEmitter3D) and not node.is_playing():
			silent += 1
	if silent > 0:
		reason = "%d of 4 emitters stayed silent %s" % [silent, when]
	elif _triggered != triggers:
		reason = "%d events triggered %s" % [_triggered, when]


func _wait_for_bank(tree, scene: Node) -> void:
	var bank: AmplitudeSoundBank = scene.get_child(0)
	for frame in 600:
		await tree.process_frame
		if bank.is_loaded():
			break
	for frame in 3:
		await tree.process_frame
