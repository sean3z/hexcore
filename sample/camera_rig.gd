extends Node3D

const MIN_DISTANCE := 8.0
const MAX_DISTANCE := 28.0
const EDGE := 18.0

var yaw := 18.0
var pitch := -40.0
var distance := 15.5
var follow_offset := Vector3.ZERO
@export var camera_config := "res://ui/combat_camera.yaml"
var follow_point := Vector3.ZERO
var follow_enabled := true
var orbiting := false
var camera: Camera3D

func _ready() -> void:
	camera = get_node_or_null("Camera3D") as Camera3D
	if camera == null:
		camera = Camera3D.new()
		camera.name = "Camera3D"
		add_child(camera)
	camera.current = true
	camera.fov = 42.0
	_load_camera_config()
	_apply_camera()

func _load_camera_config() -> void:
	var path := ProjectSettings.globalize_path(camera_config)
	if not FileAccess.file_exists(path):
		return
	for line in FileAccess.get_file_as_string(path).split("\n"):
		var trimmed := line.strip_edges()
		if trimmed == "" or trimmed.begins_with("#") or not trimmed.contains(":"):
			continue
		var key := trimmed.get_slice(":", 0).strip_edges()
		var value := trimmed.substr(trimmed.find(":") + 1).strip_edges()
		if key == "yaw":
			yaw = float(value)
		elif key == "pitch":
			pitch = float(value)
		elif key == "distance":
			distance = float(value)
		elif key == "follow_offset_x":
			follow_offset.x = float(value)
		elif key == "follow_offset_z":
			follow_offset.z = float(value)

func set_follow(point: Vector3) -> void:
	follow_point = point + follow_offset

func snap_to_follow() -> void:
	global_position = follow_point
	follow_enabled = true
	_apply_camera()

func _process(delta: float) -> void:
	var pan := Vector3.ZERO
	if Input.is_key_pressed(KEY_A) or Input.is_key_pressed(KEY_LEFT):
		pan.x -= 1.0
	if Input.is_key_pressed(KEY_D) or Input.is_key_pressed(KEY_RIGHT):
		pan.x += 1.0
	if Input.is_key_pressed(KEY_W) or Input.is_key_pressed(KEY_UP):
		pan.z -= 1.0
	if Input.is_key_pressed(KEY_S) or Input.is_key_pressed(KEY_DOWN):
		pan.z += 1.0
	var mouse := get_viewport().get_mouse_position()
	var size := get_viewport().get_visible_rect().size
	if mouse.x <= EDGE:
		pan.x -= 1.0
	elif mouse.x >= size.x - EDGE:
		pan.x += 1.0
	if mouse.y <= EDGE:
		pan.z -= 1.0
	elif mouse.y >= size.y - EDGE:
		pan.z += 1.0
	if pan != Vector3.ZERO:
		follow_enabled = false
		var basis_yaw := Basis(Vector3.UP, deg_to_rad(yaw))
		global_position += basis_yaw * pan.normalized() * 12.0 * delta
	elif follow_enabled:
		global_position = global_position.lerp(follow_point, 1.0 - exp(-4.0 * delta))
	if Input.is_key_pressed(KEY_Q):
		yaw += 70.0 * delta
	if Input.is_key_pressed(KEY_E):
		yaw -= 70.0 * delta
	_apply_camera()

func _unhandled_input(event: InputEvent) -> void:
	var hovered := get_viewport().gui_get_hovered_control()
	if hovered != null:
		return
	if event is InputEventMouseButton:
		if event.button_index == MOUSE_BUTTON_MIDDLE:
			orbiting = event.pressed
		elif event.pressed and event.button_index == MOUSE_BUTTON_WHEEL_UP:
			distance = maxf(MIN_DISTANCE, distance - 1.6)
		elif event.pressed and event.button_index == MOUSE_BUTTON_WHEEL_DOWN:
			distance = minf(MAX_DISTANCE, distance + 1.6)
	elif event is InputEventMouseMotion and orbiting:
		yaw -= event.relative.x * 0.25
		pitch = clampf(pitch - event.relative.y * 0.2, -75.0, -28.0)
	elif event is InputEventKey and event.pressed and event.keycode == KEY_SPACE:
		follow_enabled = true

func _apply_camera() -> void:
	if camera == null:
		return
	var yaw_rad := deg_to_rad(yaw)
	var pitch_rad := deg_to_rad(pitch)
	var offset := Vector3(
		sin(yaw_rad) * cos(pitch_rad),
		-sin(pitch_rad),
		cos(yaw_rad) * cos(pitch_rad)
	) * distance
	camera.global_position = global_position + offset
	camera.look_at(global_position + Vector3(0.0, 0.8, 0.0), Vector3.UP)
