extends RefCounted

var reason := ""

const LPF := 2000000010
const LPF_EXTRA := 2000000011 # in extra.ambank, not an init bank


func _frames(tree, n: int) -> void:
	for i in n:
		await tree.process_frame


func _effect(id: int) -> AmplitudeEffectRef:
	var ref := AmplitudeEffectRef.new()
	ref.id = id
	return ref


func run(tree) -> bool:
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false
	var env := AmplitudeEnvironment3D.new()
	env.effect = _effect(LPF)
	tree.root.add_child(env)
	await _frames(tree, 2)
	if env._get_spatial_state_for_tests().effect_id != LPF:
		reason = "the resolved effect is not applied (effect_id=%s)" % env._get_spatial_state_for_tests().effect_id
		return false

	# Swap to an effect whose bank is not loaded: the old effect must not stay, and one warning is logged.
	print("EXPECT_WARNINGS_BEGIN 1")
	env.effect = _effect(LPF_EXTRA)
	await _frames(tree, 2)
	print("EXPECT_WARNINGS_END")
	if env._get_spatial_state_for_tests().effect_id != 0:
		reason = "the stale effect stayed after the swap (effect_id=%s)" % env._get_spatial_state_for_tests().effect_id
		return false
	env.free()
	await _frames(tree, 2)
	return true
