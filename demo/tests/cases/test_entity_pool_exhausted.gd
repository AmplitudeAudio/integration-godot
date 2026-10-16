extends RefCounted

# Pool math: tiny_pool.config.json sets game.entities = 2. The SDK pre-allocates exactly that
# many entity slots (EngineImpl::InitializeEntityFreeList) and AddEntity fails when the free list
# is empty. The service takes one slot for the global entity (id UINT64_MAX), so one slot is left
# for nodes: the first AmplitudeEntity3D succeeds, the second fails with one push_error.

var reason := ""


func run(tree) -> bool:
	var original = ProjectSettings.get_setting("amplitude_audio/engine/config_file")
	ProjectSettings.set_setting("amplitude_audio/engine/config_file", "tiny_pool.config.amconfig")
	var err: int = Amplitude.start()
	ProjectSettings.set_setting("amplitude_audio/engine/config_file", original)
	if err != OK:
		reason = "start() failed with the tiny pool config"
		return false
	var nodes: Array[Node] = []
	print("EXPECT_ERRORS_BEGIN 1")
	for i in 2:
		var n := AmplitudeEntity3D.new()
		tree.root.add_child(n)
		nodes.append(n)
	print("EXPECT_ERRORS_END")
	for i in 3:
		await tree.process_frame
	if not Amplitude.is_running():
		reason = "engine stopped unexpectedly"
		return false
	for n in nodes:
		n.queue_free()
	await tree.process_frame
	return true
