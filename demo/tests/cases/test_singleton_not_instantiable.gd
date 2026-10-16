extends RefCounted

var reason := ""


func run(tree) -> bool:
	print("EXPECT_ERRORS_BEGIN")
	var obj = ClassDB.instantiate("Amplitude")
	print("EXPECT_ERRORS_END")
	if obj != null:
		obj.free()
		reason = "ClassDB.instantiate(\"Amplitude\") must not create an object"
		return false
	if not Engine.has_singleton("Amplitude") or Amplitude.start() != OK:
		reason = "singleton unusable"
		return false
	return true
