extends Node3D
## Spatial audio demo: the camera (which carries the default AmplitudeListener3D) walks back and forth along the
## corridor. Listen for: the room reverb inside the concrete corridor, the low-pass of the environment sphere,
## the obstruction behind the wall, the looping emitter inside the sphere, and the blended forest bed along the path.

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


func _exit_tree() -> void:
	# Godot 4.3's headless dummy renderer logs an error when a mesh is freed while a MeshInstance3D still uses it.
	# Detaching the wall mesh first keeps headless runs (CI, --quit-after) clean; windowed runs are not affected.
	var wall_mesh := get_node_or_null("Wall/MeshInstance3D") as MeshInstance3D
	if wall_mesh != null:
		wall_mesh.mesh = null
