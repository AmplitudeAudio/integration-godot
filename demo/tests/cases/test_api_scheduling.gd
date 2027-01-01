extends RefCounted
## The null driver renders in real time, so the checks use wide margins: they prove that the clock reaches the SDK,
## not that the result is exact to the sample.

var reason := ""
var _log: Array[String] = []

const FOREST := 1659849577


func _wait_seconds(tree, seconds: float) -> void:
	var deadline := Time.get_ticks_msec() + int(seconds * 1000.0)
	while Time.get_ticks_msec() < deadline:
		await tree.process_frame


func _wait_for(tree, what: String, timeout := 2.0) -> bool:
	var deadline := Time.get_ticks_msec() + int(timeout * 1000.0)
	while not _log.has(what) and Time.get_ticks_msec() < deadline:
		await tree.process_frame
	return _log.has(what)


func _play() -> AmplitudeChannel:
	_log.clear()
	var channel: AmplitudeChannel = Amplitude.play(FOREST)
	if channel != null:
		for what in ["began", "stopped", "paused", "resumed"]:
			channel.connect(what, func() -> void: _log.append(what))
	return channel


func run(tree) -> bool:
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false
	var listener := AmplitudeListener3D.new()
	tree.root.add_child(listener)
	listener.is_default = true
	await tree.process_frame

	# The clock.
	var rate := Amplitude.get_audio_clock_rate()
	if rate != 48000:
		reason = "get_audio_clock_rate should be the 48000 Hz of test.config, got %s" % rate
		return false
	var before := Amplitude.get_audio_clock()
	await _wait_seconds(tree, 0.5)
	var advanced := Amplitude.get_audio_clock() - before
	if advanced < rate / 4 or advanced > rate * 2:
		reason = "the audio clock should advance by about %s frames in 0.5 s, got %s" % [rate / 2, advanced]
		return false

	# A scheduled start.
	var channel := _play()
	var asked_at := Time.get_ticks_msec()
	if not channel.schedule_start(Amplitude.get_audio_clock() + rate):
		reason = "schedule_start should return true right after play()"
		return false
	await _wait_seconds(tree, 0.4)
	if channel.get_playback_position() > 0.0:
		reason = "a sound scheduled 1 s ahead should not have advanced after 0.4 s, got %s" % channel.get_playback_position()
		return false
	while channel.get_playback_position() <= 0.0 and Time.get_ticks_msec() - asked_at < 3000:
		await tree.process_frame
	var waited := Time.get_ticks_msec() - asked_at
	if waited < 700 or waited > 2500:
		reason = "the sound should start about 1000 ms after the call, got %s ms" % waited
		return false

	# Too late: the sound plays on.
	if channel.schedule_start(Amplitude.get_audio_clock() + rate):
		reason = "schedule_start should return false once the sound has started"
		return false
	if not channel.is_valid() or channel.get_state() == AmplitudeChannel.STOPPED:
		reason = "a refused schedule_start should leave the sound playing"
		return false

	# A scheduled seek.
	channel.set_playback_position(0.0)
	await _wait_seconds(tree, 0.2)
	channel.set_playback_position(5.0, Amplitude.get_audio_clock() + rate)
	await _wait_seconds(tree, 0.3)
	if channel.get_playback_position() > 2.0:
		reason = "a seek scheduled 1 s ahead should not have landed after 0.3 s, got %s" % channel.get_playback_position()
		return false
	await _wait_seconds(tree, 1.5)
	if channel.get_playback_position() < 5.0:
		reason = "the scheduled seek should have landed at 5 s, got %s" % channel.get_playback_position()
		return false

	# A scheduled pause, then a scheduled resume.
	channel.pause(0.0, Amplitude.get_audio_clock() + rate)
	await _wait_seconds(tree, 0.3)
	if _log.has("paused"):
		reason = "a pause scheduled 1 s ahead came within 0.3 s"
		return false
	if not await _wait_for(tree, "paused"):
		reason = "the scheduled pause never came, got %s" % [_log]
		return false
	# The SDK reports "resumed" as soon as the resume is scheduled, so the position tells when the sound moves again.
	var held := channel.get_playback_position()
	channel.resume(0.0, Amplitude.get_audio_clock() + rate)
	await _wait_seconds(tree, 0.3)
	if absf(channel.get_playback_position() - held) > 0.1:
		reason = "a resume scheduled 1 s ahead moved the sound within 0.3 s, from %s to %s" % [held, channel.get_playback_position()]
		return false
	await _wait_seconds(tree, 1.5)
	if channel.get_playback_position() < held + 0.2 or not _log.has("resumed"):
		reason = "the scheduled resume never came, still at %s, got %s" % [channel.get_playback_position(), _log]
		return false

	# A scheduled stop.
	channel.stop(0.0, Amplitude.get_audio_clock() + rate)
	await _wait_seconds(tree, 0.3)
	if _log.has("stopped") or not channel.is_valid():
		reason = "a stop scheduled 1 s ahead came within 0.3 s"
		return false
	if not await _wait_for(tree, "stopped"):
		reason = "the scheduled stop never came, got %s" % [_log]
		return false

	# Without a clock, the calls still act now.
	channel = _play()
	await _wait_seconds(tree, 0.2)
	channel.stop()
	if not await _wait_for(tree, "stopped", 0.5):
		reason = "stop() without a clock should act at once"
		return false

	# A paused engine holds the clock.
	Amplitude.pause(true)
	await _wait_seconds(tree, 0.3)
	before = Amplitude.get_audio_clock()
	await _wait_seconds(tree, 0.3)
	if Amplitude.get_audio_clock() != before:
		reason = "the audio clock should hold while the engine is paused"
		return false
	Amplitude.pause(false)
	listener.free()
	return true
