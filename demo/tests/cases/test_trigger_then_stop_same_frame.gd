extends RefCounted

var reason := ""

const PLAY_BG := 1000296407
const FOREST := 1659849577


func run(tree) -> bool:
	# The SDK queues the start of a played sound for the next frame: stopping in the same frame must not
	# run that queued work against unloaded banks.
	for round in 3:
		if Amplitude.start() != OK:
			reason = "start() failed"
			return false
		var listener := AmplitudeListener3D.new()
		tree.root.add_child(listener)
		listener.is_default = true
		var ref := AmplitudeEventRef.new()
		ref.id = PLAY_BG
		var event := AmplitudeEvent3D.new()
		event.event = ref
		tree.root.add_child(event)
		var handle: AmplitudeEventHandle = event.trigger()
		var channel: AmplitudeChannel = Amplitude._test_play(FOREST)
		if handle == null or channel == null:
			reason = "round %d: nothing was started" % round
			return false
		Amplitude.stop() # same frame
		event.free()
		listener.free()
		await tree.process_frame
	return true
