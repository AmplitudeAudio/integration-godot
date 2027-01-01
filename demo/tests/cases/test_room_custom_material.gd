extends RefCounted

var reason := ""

const LEFT := 0
const FLOOR := 2
const GYPSUM := [0.21, 0.11, 0.06, 0.11, 0.06, 0.05, 0.08, 0.10, 0.11]
const METAL := [0.01, 0.01, 0.01, 0.01, 0.02, 0.02, 0.03, 0.03, 0.03]


func _frames(tree, n: int) -> void:
	for i in n:
		await tree.process_frame


func _same(bands: PackedFloat32Array, expected: Array) -> bool:
	if bands.size() != expected.size():
		return false
	for i in expected.size():
		if absf(bands[i] - expected[i]) > 0.0001:
			return false
	return true


func _is_shown(room: Node, property: String) -> bool:
	for info in room.get_property_list():
		if info.name == property:
			return (info.usage & PROPERTY_USAGE_EDITOR) != 0
	return false


func _check_room(tree, room: Node) -> bool:
	tree.root.add_child(room)
	await _frames(tree, 2)
	var label := room.get_class()

	room.floor = room.WALL_MATERIAL_METAL
	if not _same(room._get_wall_absorption_for_tests(FLOOR), METAL):
		reason = "%s: a preset wall should keep the SDK's values, got %s" % [label, room._get_wall_absorption_for_tests(FLOOR)]
		return false

	# The custom slot shows only while it is used.
	if _is_shown(room, "left_wall_custom"):
		reason = "%s: left_wall_custom should be hidden while the wall is a preset" % label
		return false
	room.left_wall = room.WALL_MATERIAL_CUSTOM
	if not _is_shown(room, "left_wall_custom") or _is_shown(room, "right_wall_custom"):
		reason = "%s: only the custom wall should show its material" % label
		return false

	# No material yet: gypsum board, and a warning in the scene tree dock.
	if not _same(room._get_wall_absorption_for_tests(LEFT), GYPSUM) or room._get_configuration_warnings_for_tests().size() != 1:
		reason = "%s: a custom wall with no material should fall back to gypsum board with one warning, got %s and %s" % [label, room._get_wall_absorption_for_tests(LEFT), room._get_configuration_warnings_for_tests()]
		return false

	var material := AmplitudeWallMaterial.new()
	if not _same(material.absorption, GYPSUM):
		reason = "a new material should start as gypsum board, got %s" % [material.absorption]
		return false
	var bands := [0.9, 0.8, 0.7, 0.6, 0.5, 0.4, 0.3, 0.2, 0.1]
	material.absorption = PackedFloat32Array(bands)
	room.left_wall_custom = material
	if not _same(room._get_wall_absorption_for_tests(LEFT), bands) or not room._get_configuration_warnings_for_tests().is_empty():
		reason = "%s: the room should use the material, got %s" % [label, room._get_wall_absorption_for_tests(LEFT)]
		return false

	# Editing the shared resource reaches the room, and out-of-range values are clamped.
	material.absorption = PackedFloat32Array([2.0, -1.0, 0.5, 0.5, 2.0, 2.0, 2.0, 0.5, 0.5])
	if not _same(room._get_wall_absorption_for_tests(LEFT), [1.0, 0.0, 0.5, 0.5, 1.0, 1.0, 1.0, 0.5, 0.5]):
		reason = "%s: an edited material should reach the room, clamped, got %s" % [label, room._get_wall_absorption_for_tests(LEFT)]
		return false

	# The wrong number of bands: one error, nothing changes.
	print("EXPECT_ERRORS_BEGIN 1")
	material.absorption = PackedFloat32Array([0.1, 0.1, 0.1, 0.1, 0.1, 0.1, 0.1, 0.1])
	print("EXPECT_ERRORS_END")
	if material.absorption.size() != 9 or not is_equal_approx(material.absorption[0], 1.0):
		reason = "8 values should be refused, got %s" % [material.absorption]
		return false

	# A replaced material no longer drives the room.
	var other := AmplitudeWallMaterial.new()
	room.left_wall_custom = other
	material.absorption = PackedFloat32Array(bands)
	if not _same(room._get_wall_absorption_for_tests(LEFT), GYPSUM):
		reason = "%s: a replaced material should not reach the room any more" % label
		return false
	if material.get_signal_connection_list("changed").size() != 0:
		reason = "%s: the room should not listen to a replaced material" % label
		return false

	# One material on two walls: taking it off one leaves the other following its edits.
	room.right_wall = room.WALL_MATERIAL_CUSTOM
	room.right_wall_custom = other
	room.right_wall_custom = null
	room.right_wall = room.WALL_MATERIAL_METAL
	other.absorption = PackedFloat32Array(bands)
	if not _same(room._get_wall_absorption_for_tests(LEFT), bands):
		reason = "%s: a material shared by two walls should still reach the one that keeps it" % label
		return false

	# The material survives a restart of the engine.
	Amplitude.stop()
	if Amplitude.start() != OK:
		reason = "restart failed"
		return false
	await _frames(tree, 2)
	if not _same(room._get_wall_absorption_for_tests(LEFT), bands):
		reason = "%s: the material should be applied again after a restart" % label
		return false
	room.free()
	return true


func run(tree) -> bool:
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false
	for room in [AmplitudeRoom3D.new(), AmplitudeRoom2D.new()]:
		if not await _check_room(tree, room):
			return false
	return true
