extends RefCounted

var reason := ""
var _log: Array = []
var _off_main := false
var _restart_on_open := false

const MONITORS := ["Amplitude/Entities", "Amplitude/Listeners", "Amplitude/Rooms", "Amplitude/Environments"]


func _on_started() -> void:
	_log.append("started")


func _on_device(notification: int, device_name: String) -> void:
	if OS.get_thread_caller_id() != OS.get_main_thread_id():
		_off_main = true
	_log.append([notification, device_name])
	if _restart_on_open:
		_restart_on_open = false
		Amplitude.stop()
		Amplitude.start()


func _wait_log(tree, size: int) -> void:
	var deadline := Time.get_ticks_msec() + 2000
	while _log.size() < size and Time.get_ticks_msec() < deadline:
		await tree.process_frame


func _monitor_count() -> int:
	var count := 0
	for id in MONITORS:
		if Performance.has_custom_monitor(id):
			count += 1
	return count


func _run(tree) -> bool:
	# Stopped: the version is known, the device is not.
	var info := Amplitude.get_sdk_info()
	if not String(info.get("version", "")).begins_with("1.0.") or not info.has("build"):
		reason = "get_sdk_info should return version 1.0.x and build, got %s" % [info]
		return false
	if not Amplitude.get_output_device().is_empty() or _monitor_count() != 0:
		reason = "a stopped engine should have no output device and no monitors"
		return false

	if Amplitude.start() != OK:
		reason = "start() failed"
		return false
	await _wait_log(tree, 3)
	var device := Amplitude.get_output_device()
	if device.get("driver") != "null" or device.get("sample_rate") != 48000 or device.get("channels") != 2 or not device.has("name"):
		reason = "get_output_device should describe the null driver at 48000 Hz in stereo, got %s" % [device]
		return false
	var codes: Array = []
	for entry in _log:
		codes.append(entry if entry is String else entry[0])
	if codes != ["started", Amplitude.DEVICE_OPENED, Amplitude.DEVICE_STARTED]:
		reason = "expected engine_started, then DEVICE_OPENED and DEVICE_STARTED, got %s" % [_log]
		return false
	if _off_main:
		reason = "device_changed was emitted off the main thread"
		return false

	# The monitors follow the engine's objects.
	if _monitor_count() != MONITORS.size():
		reason = "expected the %s monitors %s" % [MONITORS.size(), MONITORS]
		return false
	var counts := MONITORS.map(func(id: String): return Performance.get_custom_monitor(id))
	var nodes: Array[Node] = [AmplitudeEntity3D.new(), AmplitudeListener3D.new(), AmplitudeRoom3D.new()]
	for node in nodes:
		tree.root.add_child(node)
	for i in 3:
		await tree.process_frame
	for i in nodes.size():
		if Performance.get_custom_monitor(MONITORS[i]) != counts[i] + 1:
			reason = "%s should go from %s to %s, got %s" % [MONITORS[i], counts[i], counts[i] + 1, Performance.get_custom_monitor(MONITORS[i])]
			return false
	for node in nodes:
		node.free()

	# Nothing of the old session arrives once the engine is stopped.
	_log.clear()
	Amplitude.stop()
	for i in 10:
		await tree.process_frame
	if not _log.is_empty() or _monitor_count() != 0:
		reason = "after stop() there should be no device_changed and no monitors, got %s" % [_log]
		return false

	# Repeated sessions register everything once; the harness fails this case on any error.
	for i in 5:
		_log.clear()
		if Amplitude.start() != OK:
			reason = "start() %s failed" % i
			return false
		await _wait_log(tree, 3)
		if _log.size() != 3:
			reason = "session %s should report 3 events, got %s" % [i, _log]
			return false
		Amplitude.stop()

	# A handler restarts the engine: what was left to report about the closed device is dropped.
	_log.clear()
	_restart_on_open = true
	if Amplitude.start() != OK:
		reason = "start() failed before the restart from a handler"
		return false
	await _wait_log(tree, 5)
	for i in 5:
		await tree.process_frame
	codes = _log.map(func(entry): return entry if entry is String else entry[0])
	if codes != ["started", Amplitude.DEVICE_OPENED, "started", Amplitude.DEVICE_OPENED, Amplitude.DEVICE_STARTED]:
		reason = "the closed device's DEVICE_STARTED should not reach the new session, got %s" % [_log]
		return false
	return true


func run(tree) -> bool:
	Amplitude.engine_started.connect(_on_started)
	Amplitude.device_changed.connect(_on_device)
	var ok: bool = await _run(tree)
	Amplitude.engine_started.disconnect(_on_started)
	Amplitude.device_changed.disconnect(_on_device)
	return ok
