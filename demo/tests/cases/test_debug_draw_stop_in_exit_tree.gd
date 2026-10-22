extends RefCounted

var reason := ""
const H = preload("res://tests/support_obstruction.gd")

# A root child whose _exit_tree stops the engine, like AmplitudeRuntimeNode does at quit: the debug draw node is released
# while the root is busy removing children, which must not log errors.
const STOPPER_SOURCE := """
extends Node

func _exit_tree() -> void:
	Amplitude.stop()
"""


func run(tree) -> bool:
	ProjectSettings.set_setting("amplitude_audio/obstruction/debug_draw", true)
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false
	var listener := H.listener_3d(tree)
	var emitter := H.emitter_3d(tree, Vector3(0, 0, -10), AmplitudeEmitter3D.OBSTRUCTION_MODE_MULTIPLE_RAYS)
	var wall := H.wall_3d(tree, Vector3(0, 0, -5), Vector3(5, 5, 0.5))
	await H.physics_then_process(tree, 2, 20)
	if tree.root.get_node_or_null("AmplitudeObstructionDebugDraw") == null:
		reason = "no debug draw node before the stop"
		return false

	var script := GDScript.new()
	script.source_code = STOPPER_SOURCE
	script.reload()
	var stopper := Node.new()
	stopper.set_script(script)
	tree.root.add_child(stopper)
	tree.root.remove_child(stopper)
	stopper.free()
	await H.frames(tree, 2)
	if tree.root.get_node_or_null("AmplitudeObstructionDebugDraw") != null:
		reason = "the debug draw node survived the stop"
		return false

	ProjectSettings.set_setting("amplitude_audio/obstruction/debug_draw", false)
	wall.free()
	emitter.free()
	listener.free()
	await H.frames(tree, 2)
	return true
