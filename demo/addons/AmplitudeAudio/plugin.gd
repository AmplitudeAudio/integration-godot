@tool
extends EditorPlugin
## Registers the AmplitudeRuntime autoload. It never starts the engine: the runtime does that
## in the game process only.

const AUTOLOAD_NAME := "AmplitudeRuntime"
const AUTOLOAD_PATH := "res://addons/AmplitudeAudio/runtime.gd"


func _enable_plugin() -> void:
	add_autoload_singleton(AUTOLOAD_NAME, AUTOLOAD_PATH)


func _disable_plugin() -> void:
	remove_autoload_singleton(AUTOLOAD_NAME)
