extends Node3D
## Spatial audio demo: the camera (which carries the default AmplitudeListener3D) walks back and forth along the
## corridor. Listen for: the room reverb inside the concrete corridor, the low-pass of the environment sphere,
## the obstruction behind the wall, and the blended forest bed along the path.

const START_Z := 8.0
const END_Z := -26.0
const SPEED := 2.0 # metres per second

@onready var _camera: Camera3D = $Camera3D

var _direction := -1.0


func _process(delta: float) -> void:
	var p := _camera.position
	p.z += _direction * SPEED * delta
	if p.z <= END_Z:
		p.z = END_Z
		_direction = 1.0
	elif p.z >= START_Z:
		p.z = START_Z
		_direction = -1.0
	_camera.position = p
