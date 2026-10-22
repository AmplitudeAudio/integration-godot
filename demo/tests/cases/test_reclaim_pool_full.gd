extends RefCounted

# tiny_pool.config.json leaves exactly one entity slot for nodes. An entity node that leaves the tree while a voice
# plays on it keeps its SDK entity in an orphan record. The orphan keeps the only free slot, so the pool is full. When
# the node re-enters the tree, it must take the orphan's live entity over (no AddEntity, so no pool-exhausted error),
# and the slot must not leak once everything is gone: a new node C then gets a live entity.
# No EXPECT_ERRORS block: any ERROR fails the case.

var reason := ""

const LOOP_ENTITY := 2000000007


func _frames(tree, n: int) -> void:
	for i in n:
		await tree.process_frame


func run(tree) -> bool:
	var original = ProjectSettings.get_setting("amplitude_audio/engine/config_file")
	ProjectSettings.set_setting("amplitude_audio/engine/config_file", "tiny_pool.config.amconfig")
	var err: int = Amplitude.start()
	ProjectSettings.set_setting("amplitude_audio/engine/config_file", original)
	if err != OK:
		reason = "start() failed with the tiny pool config"
		return false
	var listener := AmplitudeListener3D.new()
	tree.root.add_child(listener)
	listener.is_default = true

	var a := AmplitudeEntity3D.new()
	tree.root.add_child(a)
	var emitter := AmplitudeEmitter3D.new()
	var ref := AmplitudeSoundObjectRef.new()
	ref.id = LOOP_ENTITY
	emitter.sound = ref
	emitter.stop_on = AmplitudeEmitter3D.STOP_ON_NONE
	a.add_child(emitter)
	await _frames(tree, 5)
	var ch: AmplitudeChannel = emitter.get_channel()
	if ch == null:
		reason = "emitter below the entity did not start"
		return false

	# A leaves the tree: its entity becomes an orphan record. It keeps the only node slot (the pool
	# holds the global entity plus one node entity), so the pool is full.
	tree.root.remove_child(a)
	await _frames(tree, 2)

	# A re-enters: it must take the orphan over.
	tree.root.add_child(a)
	await _frames(tree, 3)
	if emitter._get_entity_owner_for_tests() != a:
		reason = "the emitter child does not resolve A as its entity owner after the re-add"
		return false

	a.free()
	ch.stop(0.0)
	await _frames(tree, 10)
	var c := AmplitudeEntity3D.new()
	tree.root.add_child(c)
	await _frames(tree, 2)
	if not c._get_spatial_state_for_tests().valid:
		reason = "C did not get a live SDK entity: the slot leaked"
		return false
	c.free()
	listener.free()
	return true
