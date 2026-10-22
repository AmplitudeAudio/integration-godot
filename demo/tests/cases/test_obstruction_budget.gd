extends RefCounted

var reason := ""
const H = preload("res://tests/support_obstruction.gd")


func run(tree) -> bool:
	ProjectSettings.set_setting("amplitude_audio/obstruction/ray_budget_per_frame", 4)
	ProjectSettings.set_setting("amplitude_audio/obstruction/attack_time", 0.0)
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false
	var listener := H.listener_3d(tree)
	var wall := H.wall_3d(tree, Vector3(0, 0, -5), Vector3(100, 20, 0.5))
	var emitters: Array = []
	for i in 40:
		emitters.append(H.emitter_3d(tree, Vector3(i * 0.5 - 10.0, 0, -10), AmplitudeEmitter3D.OBSTRUCTION_MODE_SINGLE_RAY))
	await H.physics_then_process(tree, 2, 2)
	var max_rays := 0
	for i in 30:
		await tree.process_frame
		max_rays = maxi(max_rays, int(Amplitude._get_spatial_stats_for_tests().rays_last_tick))
	if max_rays > 4:
		reason = "rays_last_tick reached %d with a budget of 4" % max_rays
		return false
	for i in emitters.size():
		if H.obstruction(emitters[i]) <= 0.0:
			reason = "emitter %d was never served" % i
			return false
	for e in emitters:
		e.free()
	wall.free()
	listener.free()
	await H.frames(tree, 2)
	return true
