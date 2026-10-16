extends RefCounted
## The node's "loaded" fires once per load cycle, including the reload after an engine restart.
## The engine's own signals keep their order on restart: engine_started, then bank_loaded.

var reason := ""
var _events: Array[String] = []
var _node_loaded := 0


func _on_started() -> void:
	_events.append("engine_started")


func _on_bank_loaded(file: String) -> void:
	_events.append("bank_loaded:" + file)


func _on_node_loaded() -> void:
	_node_loaded += 1


func run(tree) -> bool:
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false
	var ref := AmplitudeSoundBankRef.new()
	ref.file = "init.ambank"
	var bank := AmplitudeSoundBank.new()
	bank.bank = ref
	bank.load_on = AmplitudeSoundBank.LOAD_ON_READY
	bank.loaded.connect(_on_node_loaded)
	tree.root.add_child(bank)
	await tree.process_frame
	for i in 3:
		await tree.process_frame
	if _node_loaded != 1:
		reason = "node loaded fired %d time(s) for the first load (expected 1)" % _node_loaded
		return false

	Amplitude.stop()
	Amplitude.engine_started.connect(_on_started)
	Amplitude.bank_loaded.connect(_on_bank_loaded)
	var err: int = Amplitude.start()
	for i in 5:
		await tree.process_frame
	Amplitude.engine_started.disconnect(_on_started)
	Amplitude.bank_loaded.disconnect(_on_bank_loaded)
	bank.free()
	if err != OK:
		reason = "restart failed"
		return false
	var expected := ["engine_started", "bank_loaded:init.ambank"]
	if _events != expected:
		reason = "unexpected events: %s (expected exactly %s)" % [_events, expected]
		return false
	if _node_loaded != 2:
		reason = "node loaded fired %d time(s) in total (expected 2: one per load cycle)" % _node_loaded
		return false
	return true
