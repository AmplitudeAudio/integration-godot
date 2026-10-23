extends RefCounted

var reason := ""


func _names(objects: Array) -> Array:
	var names := []
	for o in objects:
		names.append(o["name"])
	return names


func _find(objects: Array, p_name: String) -> Dictionary:
	for o in objects:
		if o["name"] == p_name:
			return o
	return {}


func run(tree) -> bool:
	var index := AmplitudeProjectIndex.new()
	if index.load("res://amplitude/sources") != OK:
		reason = "load of the demo sources failed"
		return false

	var sounds := index.get_objects("sound")
	var attenuated := _find(sounds, "attenuated_beep")
	if attenuated.is_empty() or attenuated["id"] != 2000000013 or _find(sounds, "beep").is_empty():
		reason = "sounds should include attenuated_beep (2000000013) and beep"
		return false

	var init_bank := _find(index.get_objects("soundbank"), "init")
	if init_bank.is_empty() or init_bank["bank_file"] != "init.ambank":
		reason = "soundbank init should have bank_file init.ambank, got %s" % [init_bank]
		return false

	var switch_obj := _find(index.get_objects("switch"), "test_switch")
	if switch_obj.is_empty():
		reason = "test_switch missing"
		return false
	if _names(index.get_switch_states(switch_obj["id"])) != ["a", "b"]:
		reason = "test_switch states should be [a, b]"
		return false

	var shape := index.get_attenuation(2000000013)
	if shape.is_empty() or shape["kind"] != 0 or shape["inner"] != PackedFloat32Array([1.0]) or shape["outer"] != PackedFloat32Array([10.0]):
		reason = "attenuation of attenuated_beep should be sphere 1/10, got %s" % [shape]
		return false
	if not index.get_attenuation(2000000001).is_empty():
		reason = "beep has no attenuation"
		return false

	var buses := _names(index.get_objects("bus"))
	if not buses.has("master") or not buses.has("voices"):
		reason = "buses should contain master and voices, got %s" % [buses]
		return false
	if not index.get_errors().is_empty():
		reason = "demo sources should parse without errors: %s" % [index.get_errors()]
		return false

	var broken := AmplitudeProjectIndex.new()
	if broken.load("res://tests/fixtures/broken_sources") != OK:
		reason = "load of the broken fixture failed"
		return false
	if broken.get_errors().size() != 1 or _find(broken.get_objects("sound"), "ok").is_empty():
		reason = "broken fixture should give one error and list ok, got %s" % [broken.get_errors()]
		return false

	for path in ["", "res://does_not_exist", "/nonexistent/abs"]:
		var missing := AmplitudeProjectIndex.new()
		if missing.load(path) != OK or not missing.get_objects("sound").is_empty() or not missing.get_errors().is_empty():
			reason = "load('%s') should be OK and empty" % path
			return false
	return true
