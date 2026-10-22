extends RefCounted
## Shared helpers of the instancing cases. Not a case itself (the runner only loads test_*.gd).

const FOREST := 1659849577


static func frames(tree, n: int) -> void:
	for i in n:
		await tree.process_frame


static func listener(tree) -> AmplitudeListener3D:
	var l := AmplitudeListener3D.new()
	tree.root.add_child(l)
	l.is_default = true
	return l


## A 3D emitter on the forest loop. It is NOT added to the tree and does not play until the caller says so.
static func emitter(mode: int, play_on := AmplitudeEmitter3D.PLAY_ON_NONE) -> AmplitudeEmitter3D:
	var e := AmplitudeEmitter3D.new()
	var s := AmplitudeSoundObjectRef.new()
	s.id = FOREST
	e.sound = s
	e.play_on = play_on
	e.instance_mode = mode
	return e


static func instance(pos := Vector3.ZERO) -> AmplitudeSoundInstance3D:
	var i := AmplitudeSoundInstance3D.new()
	i.position = pos
	return i
