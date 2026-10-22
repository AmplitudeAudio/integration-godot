extends RefCounted

var reason := ""


func run(tree) -> bool:
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false

	var good := AmplitudeEffectRef.new()
	good.id = 2000000010
	if not good.is_valid():
		reason = "effect 2000000010 (lpf) should be valid"
		return false

	var bad := AmplitudeEffectRef.new()
	bad.id = 99
	if bad.is_valid():
		reason = "effect 99 should not be valid"
		return false

	var empty := AmplitudeEffectRef.new()
	if empty.is_valid():
		reason = "an unset effect ref should not be valid"
		return false

	return true
