extends RefCounted

# Emitter, event and sound bank nodes report editor configuration warnings while their reference is missing or empty.

var reason := ""


func _warnings(node: Node) -> PackedStringArray:
	return node.call("_get_configuration_warnings_for_tests")


func run(tree) -> bool:
	var emitter := AmplitudeEmitter3D.new()
	var event := AmplitudeEvent3D.new()
	var bank := AmplitudeSoundBank.new()
	if _warnings(emitter).is_empty() or _warnings(event).is_empty() or _warnings(bank).is_empty():
		reason = "missing refs should warn"
		return false

	var sound := AmplitudeSoundObjectRef.new()
	emitter.sound = sound
	if _warnings(emitter).is_empty():
		reason = "empty sound ref should warn"
		return false
	sound.id = 2000000001
	if not _warnings(emitter).is_empty():
		reason = "emitter with a sound id should not warn"
		return false

	var event_ref := AmplitudeEventRef.new()
	event_ref.name = "play_beep"
	event.event = event_ref
	if not _warnings(event).is_empty():
		reason = "event with a name should not warn"
		return false

	var bank_ref := AmplitudeSoundBankRef.new()
	bank.bank = bank_ref
	if _warnings(bank).is_empty():
		reason = "empty bank file should warn"
		return false
	bank_ref.file = "res://amplitude/build/init.ambank"
	if _warnings(bank).is_empty():
		reason = "res:// bank file should warn"
		return false
	bank_ref.file = "init.ambank"
	if not _warnings(bank).is_empty():
		reason = "valid bank file should not warn"
		return false
	emitter.free()
	event.free()
	bank.free()
	return true
