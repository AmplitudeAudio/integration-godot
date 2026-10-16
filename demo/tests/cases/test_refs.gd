extends RefCounted

var reason := ""


func run(tree) -> bool:
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false

	var event := AmplitudeEventRef.new()
	event.id = 1000296407
	if not event.is_valid():
		reason = "event ref by id should be valid"
		return false

	var by_name := AmplitudeEventRef.new()
	by_name.name = "play_bg"
	if not by_name.is_valid():
		reason = "event ref by name should be valid"
		return false

	print("EXPECT_ERRORS_BEGIN")
	var unknown := AmplitudeEventRef.new()
	unknown.id = 999
	var unknown_valid := unknown.is_valid()
	print("EXPECT_ERRORS_END")
	if unknown_valid:
		reason = "event ref id 999 should be invalid"
		return false

	var sound := AmplitudeSoundObjectRef.from_value(2000000001)
	if sound == null or not sound.is_valid():
		reason = "sound object ref from int id should be valid"
		return false

	var bus := AmplitudeBusRef.new()
	bus.id = 2
	if not bus.is_valid():
		reason = "bus ref id 2 should be valid"
		return false

	print("EXPECT_ERRORS_BEGIN")
	var bad := AmplitudeSoundObjectRef.from_value(Vector2())
	print("EXPECT_ERRORS_END")
	if bad != null:
		reason = "from_value(Vector2) should return null"
		return false

	await tree.process_frame
	return true
