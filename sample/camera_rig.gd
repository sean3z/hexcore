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
var combat_frame := true
var combat_min_distance := 12.0
var combat_max_distance := 42.0
var combat_distance_step := 1.4
var combat_fill := 0.62
var safe_padding := 14.0
var safe_top := 156.0
var safe_bottom := 184.0
var safe_left := 16.0
var safe_right := 438.0
var nameplate_height := 2.2
var framing_combat := false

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
		elif key == "combat_frame":
			combat_frame = value == "true" or value == "1"
		elif key == "combat_min_distance":
			combat_min_distance = float(value)
		elif key == "combat_max_distance":
			combat_max_distance = float(value)
		elif key == "combat_distance_step":
			combat_distance_step = float(value)
		elif key == "combat_fill":
			combat_fill = float(value)
		elif key == "safe_padding":
			safe_padding = float(value)
		elif key == "safe_top":
			safe_top = float(value)
		elif key == "safe_bottom":
			safe_bottom = float(value)
		elif key == "safe_left":
			safe_left = float(value)
		elif key == "safe_right":
			safe_right = float(value)
		elif key == "nameplate_height":
			nameplate_height = float(value)

func set_follow(point: Vector3) -> void:
	framing_combat = false
	follow_point = point + follow_offset

func snap_to_party(point: Vector3) -> void:
	framing_combat = false
	follow_enabled = true
	follow_point = point
	global_position = follow_point
	if distance < 12.0:
		distance = 16.0
	_apply_camera()

func frame_party(points: Array, view_size: Vector2, hud_safe: Rect2 = Rect2()) -> void:
	if points.is_empty() or camera == null:
		return
	var total := Vector3.ZERO
	for point in points:
		total += point
	follow_enabled = true
	framing_combat = false
	follow_point = total / float(points.size())
	global_position = follow_point
	distance = 16.0
	_apply_camera()

func safe_rect(view_size: Vector2, hud_safe: Rect2 = Rect2()) -> Rect2:
	if hud_safe.size.x > 1.0 and hud_safe.size.y > 1.0:
		if hud_safe.size.x > safe_padding * 4.0 and hud_safe.size.y > safe_padding * 4.0:
			var padded := hud_safe.grow(-safe_padding)
			if padded.size.x > 48.0 and padded.size.y > 48.0:
				return padded
		return hud_safe
	var left := minf(safe_left, view_size.x * 0.08)
	var top := minf(safe_top, view_size.y * 0.18)
	var right := minf(safe_right, view_size.x * 0.30)
	var bottom := minf(safe_bottom, view_size.y * 0.22)
	return Rect2(
		left,
		top,
		maxf(view_size.x - left - right, 1.0),
		maxf(view_size.y - top - bottom, 1.0)
	)

func frame_combatants(points: Array, view_size: Vector2, hud_safe: Rect2 = Rect2()) -> void:
	if not combat_frame or points.is_empty() or camera == null:
		return
	var bounds_min: Vector3 = points[0]
	var bounds_max: Vector3 = points[0]
	for point in points:
		var pos: Vector3 = point
		bounds_min.x = minf(bounds_min.x, pos.x)
		bounds_min.y = minf(bounds_min.y, pos.y)
		bounds_min.z = minf(bounds_min.z, pos.z)
		bounds_max.x = maxf(bounds_max.x, pos.x)
		bounds_max.y = maxf(bounds_max.y, pos.y)
		bounds_max.z = maxf(bounds_max.z, pos.z)
	var center := (bounds_min + bounds_max) * 0.5
	framing_combat = true
	follow_enabled = true
	follow_point = center + Vector3(-1.6, 0.0, 1.2)
	global_position = follow_point
	var safe := safe_rect(view_size, hud_safe)
	distance = combat_min_distance
	var framed := false
	for _i in 36:
		_apply_camera()
		if _points_inside_safe(points, safe):
			framed = true
			break
		if distance >= combat_max_distance:
			break
		distance = minf(combat_max_distance, distance + combat_distance_step)
	if not framed:
		distance = combat_max_distance
		_apply_camera()
		return
	var step := maxf(combat_distance_step * 0.25, 0.15)
	while distance - step >= combat_min_distance:
		var previous := distance
		distance -= step
		_apply_camera()
		if not _points_inside_safe(points, safe):
			distance = previous
			_apply_camera()
			return
	_apply_camera()

func _center_bounds_in_safe(points: Array, safe: Rect2) -> void:
	if camera == null or points.is_empty():
		return
	var safe_center := safe.position + safe.size * 0.5
	for _i in 16:
		var screen := _screen_bounds(points)
		if screen.size.x <= 1.0 or screen.size.y <= 1.0:
			return
		var delta := (screen.position + screen.size * 0.5) - safe_center
		if delta.length() < 4.0:
			return
		var right := camera.global_transform.basis.x
		var view_up := camera.global_transform.basis.y
		var ground := Vector3(right.x, 0.0, right.z)
		if ground.length() < 0.001:
			ground = Vector3.RIGHT
		ground = ground.normalized()
		var depth := Vector3(-view_up.x, 0.0, -view_up.z)
		if depth.length() < 0.001:
			depth = Vector3.FORWARD
		depth = depth.normalized()
		var scale := clampf(distance * 0.0022, 0.02, 0.12)
		follow_point += ground * delta.x * scale
		follow_point += depth * delta.y * scale
		follow_point.x = clampf(follow_point.x, -8.0, 48.0)
		follow_point.z = clampf(follow_point.z, -8.0, 48.0)
		global_position = follow_point
		_apply_camera()

func _screen_bounds(points: Array) -> Rect2:
	var min_p := Vector2(INF, INF)
	var max_p := Vector2(-INF, -INF)
	for point in points:
		var feet: Vector3 = point
		for sample in [feet, feet + Vector3(0.0, nameplate_height, 0.0)]:
			var projected := camera.unproject_position(sample)
			min_p.x = minf(min_p.x, projected.x)
			min_p.y = minf(min_p.y, projected.y)
			max_p.x = maxf(max_p.x, projected.x)
			max_p.y = maxf(max_p.y, projected.y)
	return Rect2(min_p, max_p - min_p)

func _screen_fill(points: Array, safe: Rect2) -> float:
	var screen := _screen_bounds(points)
	if safe.size.x <= 1.0 or safe.size.y <= 1.0:
		return 1.0
	return maxf(screen.size.x / safe.size.x, screen.size.y / safe.size.y)

func combatants_framed(points: Array, view_size: Vector2, hud_safe: Rect2 = Rect2()) -> bool:
	if camera == null or points.is_empty():
		return false
	return _points_inside_safe(points, safe_rect(view_size, hud_safe))

func _points_inside_safe(points: Array, safe: Rect2) -> bool:
	for point in points:
		var feet: Vector3 = point
		var head := feet + Vector3(0.0, nameplate_height, 0.0)
		if not safe.has_point(camera.unproject_position(feet)):
			return false
		if not safe.has_point(camera.unproject_position(head)):
			return false
	return true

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
			framing_combat = false
		elif event.pressed and event.button_index == MOUSE_BUTTON_WHEEL_DOWN:
			distance = minf(maxf(MAX_DISTANCE, combat_max_distance), distance + 1.6)
			framing_combat = false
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
