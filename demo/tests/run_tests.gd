extends SceneTree
## Headless integration test runner.
## Runs every cases/test_*.gd (each has `func run(tree) -> bool`) and exits 0 on success, 1 otherwise.

const CASES_DIR := "res://tests/cases"
const TEST_CONFIG := "test.config.amconfig"


const WATCHDOG_SECONDS := 120.0


func _initialize() -> void:
	# A script error inside a case coroutine would otherwise hang the run forever.
	create_timer(WATCHDOG_SECONDS, true, false, true).timeout.connect(_on_watchdog)
	_run_all()


func _on_watchdog() -> void:
	print("FAIL watchdog: tests did not finish within %d seconds" % int(WATCHDOG_SECONDS))
	quit(1)


func _run_all() -> void:
	var failures := 0
	# The root is not inside the tree before the first frame.
	await process_frame
	# "--only=<substring>" (after "--") runs just the matching cases.
	var only := ""
	for arg in OS.get_cmdline_user_args():
		if arg.begins_with("--only="):
			only = arg.substr(7)
	var files := DirAccess.get_files_at(CASES_DIR)
	files.sort()
	for file in files:
		if not (file.begins_with("test_") and file.ends_with(".gd")):
			continue
		var name := file.get_basename()
		if not only.is_empty() and not name.contains(only):
			continue
		_reset_settings()
		var script: GDScript = load("%s/%s" % [CASES_DIR, file])
		if script == null or not script.can_instantiate():
			failures += 1
			print("FAIL %s: script failed to load" % name)
			continue
		var case = script.new()
		# A failing case may leave its nodes behind: they must not leak into the next one.
		var before := root.get_children()
		var ok: bool = await case.run(self)
		Amplitude.stop()
		for child in root.get_children():
			if not before.has(child):
				child.free()
		if "skipped" in case and case.skipped:
			print("SKIP ", name)
		elif ok:
			print("PASS ", name)
		else:
			failures += 1
			print("FAIL %s: %s" % [name, case.reason if "reason" in case else "returned false"])
	print("%d failure(s)" % failures)
	quit(1 if failures > 0 else 0)


func _reset_settings() -> void:
	Amplitude.stop()
	ProjectSettings.set_setting("amplitude_audio/project/build_path", "res://amplitude/build")
	ProjectSettings.set_setting("amplitude_audio/engine/config_file", TEST_CONFIG)
	ProjectSettings.set_setting("amplitude_audio/engine/units_per_meter", 1.0)
	ProjectSettings.set_setting("amplitude_audio/obstruction/attack_time", 0.05)
	ProjectSettings.set_setting("amplitude_audio/obstruction/debug_draw", false)
	ProjectSettings.set_setting("amplitude_audio/obstruction/release_time", 0.25)
	ProjectSettings.set_setting("amplitude_audio/obstruction/ray_budget_per_frame", 16)
	ProjectSettings.set_setting("amplitude_audio/obstruction/material_amounts", {})
	ProjectSettings.set_setting("amplitude_audio/obstruction/group_amounts", {})
	ProjectSettings.set_setting("amplitude_audio/engine/init_banks", PackedStringArray(["init.ambank"]))
