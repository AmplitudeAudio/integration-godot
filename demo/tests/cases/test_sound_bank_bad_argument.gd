extends RefCounted
## A wrong-type bank argument gives exactly one error, and an empty file name gives exactly one error.

var reason := ""


func run(tree) -> bool:
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false
	print("EXPECT_ERRORS_BEGIN 1")
	var wrong_type: int = Amplitude.load_bank(42)
	print("EXPECT_ERRORS_END")
	if wrong_type == OK:
		reason = "load_bank(42) reported success"
		return false
	print("EXPECT_ERRORS_BEGIN 1")
	var empty_name: int = Amplitude.load_bank("")
	print("EXPECT_ERRORS_END")
	if empty_name == OK:
		reason = "load_bank(\"\") reported success"
		return false
	return true
