extends RefCounted

# A name passed straight to the singleton is the intended way to call it: it never nudges "resolved by name", on any
# call. A stored typed reference with only a name still warns once per instance.

var reason := ""


func run(tree) -> bool:
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false
	var listener := AmplitudeListener3D.new()
	tree.root.add_child(listener)
	listener.is_default = true
	await tree.process_frame

	print("EXPECT_WARNINGS_BEGIN 0")
	var first = Amplitude.play("beep")
	var second = Amplitude.play("beep")
	var event = Amplitude.trigger_event("play_beep")
	var event2 = Amplitude.trigger_event("play_beep")
	print("EXPECT_WARNINGS_END")
	if first == null or second == null or event == null or event2 == null:
		reason = "calls by name should work"
		return false

	var stored := AmplitudeSoundObjectRef.new()
	stored.name = "beep"
	print("EXPECT_WARNINGS_BEGIN 1")
	Amplitude.play(stored)
	Amplitude.play(stored)
	print("EXPECT_WARNINGS_END")

	Amplitude.stop_all()
	listener.free()
	await tree.process_frame
	return true
