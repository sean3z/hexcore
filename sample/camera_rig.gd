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
var combat_min_distance := 8.0
var combat_max_distance := 22.0
var combat_distance_step := 1.4
var combat_fill := 0.62
var safe_padding := 14.0
var safe_top := 156.0
var safe_bottom := 184.0
var safe_left := 16.0
var safe_right := 438.0
var nameplate_height := 2.2
var framing_combat := false
var combat_focus_radius_feet := 40.0
var min_unit_height_px := 70.0
var reference_view_height := 900.0
var shake_time := 0.0
var shake_strength := 0.0
var locked := false
var edge_pan_enabled := false
var edge_pan_delay := 0.28
var edge_hold := 0.0
var edge_pan_dir := Vector2.ZERO
var leash_radius := 16.0
var area_margin := 4.0
var area_min := Vector3(-4.0, 0.0, -4.0)
var area_max := Vector3(40.0, 0.0, 32.0)
var party_anchor := Vector3.ZERO
var pan_cursors: Dictionary = {}
var rotate_sensitivity := 0.25
var pitch_sensitivity := 0.20
var pan_speed := 12.0
var zoom_step := 1.6
var zoom_min := MIN_DISTANCE
var zoom_max := MAX_DISTANCE
var tactical := false
var saved_pitch := -40.0
var saved_distance := 15.5
var rotate_tween: Tween
var overview_mode := false

func _ready() -> void:
	_ensure_camera_actions()
	_load_camera_settings()
	camera = get_node_or_null("Camera3D") as Camera3D
	if camera == null:
		camera = Camera3D.new()
		camera.name = "Camera3D"
		add_child(camera)
	camera.current = true
	camera.fov = 42.0
	camera.near = 0.05
	camera.far = 280.0
	_load_camera_config()
	_apply_camera()

func add_shake(amount: float) -> void:
	shake_strength = max(shake_strength, clampf(amount, 0.0, 1.0))
	shake_time = 0.28

func _load_camera_config() -> void:
	var yaml := load("res://ui/yaml_config.gd")
	var values: Dictionary = yaml.load_map(camera_config)
	yaw = yaml.as_float(values, "yaw", yaw, -360.0, 360.0)
	pitch = yaml.as_float(values, "pitch", pitch, -89.0, 89.0)
	distance = yaml.as_float(values, "distance", distance, 0.1, 200.0)
	follow_offset.x = yaml.as_float(values, "follow_offset_x", follow_offset.x, -50.0, 50.0)
	follow_offset.z = yaml.as_float(values, "follow_offset_z", follow_offset.z, -50.0, 50.0)
	if values.has("combat_frame"):
		combat_frame = bool(values["combat_frame"])
	combat_min_distance = yaml.as_float(values, "combat_min_distance", combat_min_distance, 0.1, 200.0)
	combat_max_distance = yaml.as_float(values, "combat_max_distance", combat_max_distance, 0.1, 200.0)
	combat_distance_step = yaml.as_float(values, "combat_distance_step", combat_distance_step, 0.01, 20.0)
	combat_fill = yaml.as_float(values, "combat_fill", combat_fill, 0.05, 1.0)
	safe_padding = yaml.as_float(values, "safe_padding", safe_padding, 0.0, 200.0)
	safe_top = yaml.as_float(values, "safe_top", safe_top, 0.0, 800.0)
	safe_bottom = yaml.as_float(values, "safe_bottom", safe_bottom, 0.0, 800.0)
	safe_left = yaml.as_float(values, "safe_left", safe_left, 0.0, 800.0)
	safe_right = yaml.as_float(values, "safe_right", safe_right, 0.0, 800.0)
	nameplate_height = yaml.as_float(values, "nameplate_height", nameplate_height, 0.1, 20.0)
	combat_focus_radius_feet = yaml.as_float(values, "combat_focus_radius_feet", combat_focus_radius_feet, 1.0, 200.0)
	min_unit_height_px = yaml.as_float(values, "min_unit_height_px", min_unit_height_px, 1.0, 400.0)
	reference_view_height = yaml.as_float(values, "reference_view_height", reference_view_height, 100.0, 4000.0)
	if values.has("edge_pan"):
		edge_pan_enabled = bool(values["edge_pan"])
	edge_pan_delay = yaml.as_float(values, "edge_pan_delay", edge_pan_delay, 0.05, 2.0)
	leash_radius = yaml.as_float(values, "camera_leash", leash_radius, 4.0, 80.0)
	area_margin = yaml.as_float(values, "area_margin", area_margin, 0.0, 20.0)

func set_follow(point: Vector3) -> void:
	framing_combat = false
	follow_point = point + follow_offset
	party_anchor = point

func set_edge_pan_enabled(enabled: bool) -> void:
	edge_pan_enabled = enabled
	if not enabled:
		edge_hold = 0.0
		edge_pan_dir = Vector2.ZERO
		_restore_cursor()

func set_play_bounds(width_cells: int, height_cells: int, party: Vector3, cell: float = 2.0) -> void:
	overview_mode = false
	zoom_min = MIN_DISTANCE
	zoom_max = maxf(MAX_DISTANCE, combat_max_distance)
	area_min = Vector3(-area_margin, 0.0, -area_margin)
	area_max = Vector3(float(width_cells) * cell + area_margin, 0.0, float(height_cells) * cell + area_margin)
	party_anchor = party
	_clamp_focus()

func configure_overview(focus: Vector3, party: Vector3, half_width: float, half_depth: float, shot_distance: float, shot_pitch: float) -> void:
	overview_mode = true
	locked = false
	combat_frame = false
	framing_combat = false
	follow_enabled = false
	leash_radius = 0.0
	zoom_min = 18.0
	zoom_max = 78.0
	area_min = Vector3(-half_width, 0.0, -half_depth)
	area_max = Vector3(half_width, 0.0, half_depth)
	follow_point = focus
	party_anchor = party
	global_position = focus
	distance = clampf(shot_distance, zoom_min, zoom_max)
	pitch = shot_pitch
	_clamp_focus()
	_apply_camera()

func snap_to_selected(point: Vector3) -> void:
	framing_combat = false
	follow_enabled = true
	follow_point = point
	party_anchor = point
	global_position = point
	_clamp_focus()
	_apply_camera()

func snap_shot(point: Vector3, shot_distance: float, shot_pitch: float) -> void:
	entry_skip_requested = true
	entry_panning = false
	if entry_tween != null and entry_tween.is_valid():
		entry_tween.kill()
	locked = true
	framing_combat = false
	follow_enabled = false
	follow_point = point
	global_position = point
	distance = shot_distance
	pitch = shot_pitch
	_apply_camera()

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

func recenter_combat() -> void:
	follow_enabled = true
	framing_combat = true

func frame_combatants(points: Array, view_size: Vector2, hud_safe: Rect2 = Rect2(), aabbs: Array = []) -> void:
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
	follow_point = center
	global_position = follow_point
	var safe := safe_rect(view_size, hud_safe)
	distance = clampf(minf(distance, 14.0), combat_min_distance, combat_max_distance)
	_apply_camera()
	for _i in 14:
		_center_bounds_in_safe(points, safe)
		var fill := _screen_fill_smaller(points, safe)
		var inside := _points_inside_safe(points, safe)
		if inside and fill >= maxf(combat_fill, 0.55) * 0.92 and fill <= maxf(combat_fill, 0.55) * 1.12:
			break
		if not inside or fill > combat_fill:
			distance = minf(combat_max_distance, distance + maxf(combat_distance_step * 0.5, 0.4))
		else:
			distance = maxf(combat_min_distance, distance - maxf(combat_distance_step * 0.5, 0.4))
		global_position = follow_point
		_apply_camera()
		if distance <= combat_min_distance + 0.01 or distance >= combat_max_distance - 0.01:
			_center_bounds_in_safe(points, safe)
			if _points_inside_safe(points, safe):
				break
	# Keep every combatant inside even if the fill target cannot be reached.
	var guard := 0
	while not _points_inside_safe(points, safe) and distance < combat_max_distance and guard < 24:
		distance = minf(combat_max_distance, distance + maxf(combat_distance_step * 0.35, 0.3))
		_apply_camera()
		_center_bounds_in_safe(points, safe)
		guard += 1
	# Prefer a closer camera so units meet the minimum on-screen height.
	guard = 0
	while distance > combat_min_distance and guard < 36:
		var previous := distance
		distance = maxf(combat_min_distance, distance - maxf(combat_distance_step * 0.35, 0.25))
		_apply_camera()
		_center_bounds_in_safe(points, safe)
		var tall_enough := aabbs.is_empty() or framed_units_meet_min_height(aabbs, view_size)
		if not _points_inside_safe(points, safe):
			distance = previous
			_apply_camera()
			_center_bounds_in_safe(points, safe)
			break
		if tall_enough and _screen_fill_smaller(points, safe) >= maxf(combat_fill, 0.55):
			break
		guard += 1
	if not aabbs.is_empty():
		guard = 0
		while not framed_units_meet_min_height(aabbs, view_size) and distance > combat_min_distance and guard < 36:
			distance = maxf(combat_min_distance, distance - maxf(combat_distance_step * 0.3, 0.2))
			_apply_camera()
			_center_bounds_in_safe(points, safe)
			if not _points_inside_safe(points, safe):
				distance = minf(combat_max_distance, distance + maxf(combat_distance_step * 0.3, 0.2))
				_apply_camera()
				_center_bounds_in_safe(points, safe)
				break
			guard += 1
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
		var view_h := maxf(get_viewport().get_visible_rect().size.y, 1.0)
		var world_per_px := (2.0 * distance * tan(deg_to_rad(camera.fov) * 0.5)) / view_h
		follow_point += ground * delta.x * world_per_px
		follow_point += depth * delta.y * world_per_px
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

func _screen_fill_smaller(points: Array, safe: Rect2) -> float:
	var screen := _screen_bounds(points)
	var smaller := minf(safe.size.x, safe.size.y)
	if smaller <= 1.0:
		return 1.0
	return maxf(screen.size.x, screen.size.y) / smaller

func combatants_framed(points: Array, view_size: Vector2, hud_safe: Rect2 = Rect2()) -> bool:
	if camera == null or points.is_empty():
		return false
	return _points_inside_safe(points, safe_rect(view_size, hud_safe))

func scaled_min_unit_height_px(view_size: Vector2) -> float:
	var scale := 1.0
	if reference_view_height > 1.0:
		scale = view_size.y / reference_view_height
	return min_unit_height_px * scale

func unit_aabb_screen_height(aabb: AABB) -> float:
	if camera == null:
		return 0.0
	var min_y := INF
	var max_y := -INF
	for x in [aabb.position.x, aabb.position.x + aabb.size.x]:
		for y in [aabb.position.y, aabb.position.y + aabb.size.y]:
			for z in [aabb.position.z, aabb.position.z + aabb.size.z]:
				var projected := camera.unproject_position(Vector3(x, y, z))
				min_y = minf(min_y, projected.y)
				max_y = maxf(max_y, projected.y)
	return maxf(max_y - min_y, 0.0)

func framed_units_meet_min_height(aabbs: Array, view_size: Vector2) -> bool:
	if camera == null or aabbs.is_empty():
		return false
	var minimum := min_unit_height_px
	var scale := 1.0
	if view_size.y > 1.0 and reference_view_height > 1.0:
		scale = reference_view_height / view_size.y
	for item in aabbs:
		var aabb: AABB = item
		if unit_aabb_screen_height(aabb) * scale + 0.5 < minimum:
			return false
	return true

func combatants_fill_safe(points: Array, view_size: Vector2, hud_safe: Rect2 = Rect2(), minimum: float = 0.55) -> bool:
	if camera == null or points.is_empty():
		return false
	var safe := safe_rect(view_size, hud_safe)
	if safe.size.x <= 1.0 or safe.size.y <= 1.0:
		return false
	var screen := _screen_bounds(points)
	var smaller := minf(safe.size.x, safe.size.y)
	if smaller <= 1.0:
		return false
	return maxf(screen.size.x, screen.size.y) / smaller >= minimum

func _points_inside_safe(points: Array, safe: Rect2) -> bool:
	for point in points:
		var feet: Vector3 = point
		var head := feet + Vector3(0.0, nameplate_height, 0.0)
		if not safe.has_point(camera.unproject_position(feet)):
			return false
		if not safe.has_point(camera.unproject_position(head)):
			return false
	return true

var entry_panning := false
var entry_skip_requested := false
var entry_tween: Tween

func skip_entry_pan() -> void:
	entry_skip_requested = true
	entry_panning = false
	if entry_tween != null and entry_tween.is_valid():
		entry_tween.kill()
	snap_to_follow()

func play_entry_pan(from_point: Vector3, to_point: Vector3, duration: float) -> void:
	entry_skip_requested = false
	entry_panning = true
	follow_enabled = false
	global_position = from_point
	follow_point = to_point
	_apply_camera()
	if entry_tween != null and entry_tween.is_valid():
		entry_tween.kill()
	entry_tween = create_tween()
	var tween := entry_tween
	tween.tween_property(self, "global_position", to_point, maxf(duration, 0.05))
	tween.tween_callback(func():
		if not entry_skip_requested:
			entry_panning = false
			follow_enabled = true
			snap_to_follow()
	)

func snap_to_follow() -> void:
	global_position = follow_point
	follow_enabled = true
	_clamp_focus()
	_apply_camera()

func _process(delta: float) -> void:
	if locked:
		_apply_camera()
		return
	var pan := Vector3.ZERO
	if Input.is_action_pressed("camera_pan_left"):
		pan.x -= 1.0
	if Input.is_action_pressed("camera_pan_right"):
		pan.x += 1.0
	if Input.is_action_pressed("camera_pan_forward"):
		pan.z -= 1.0
	if Input.is_action_pressed("camera_pan_back"):
		pan.z += 1.0
	var edge := _edge_pan_vector(delta)
	if edge != Vector3.ZERO:
		pan += edge
	if pan != Vector3.ZERO:
		follow_enabled = false
		var basis_yaw := Basis(Vector3.UP, deg_to_rad(yaw))
		global_position += basis_yaw * pan.normalized() * pan_speed * delta
	elif follow_enabled:
		global_position = global_position.lerp(follow_point, 1.0 - exp(-4.0 * delta))
	_clamp_focus()
	if shake_time > 0.0:
		shake_time = max(0.0, shake_time - delta)
		var mag := shake_strength * shake_time * 1.8
		global_position += Vector3(randf_range(-mag, mag), 0.0, randf_range(-mag, mag))
		if shake_time <= 0.0:
			shake_strength = 0.0
	_apply_camera()

func _unhandled_input(event: InputEvent) -> void:
	var hovered := get_viewport().gui_get_hovered_control()
	if hovered != null:
		return
	if event is InputEventMouseButton:
		if event.button_index == MOUSE_BUTTON_MIDDLE:
			orbiting = event.pressed
		elif event.pressed and event.button_index == MOUSE_BUTTON_WHEEL_UP:
			_zoom(-zoom_step)
		elif event.pressed and event.button_index == MOUSE_BUTTON_WHEEL_DOWN:
			_zoom(zoom_step)
	elif event is InputEventMouseMotion and orbiting:
		yaw -= event.relative.x * rotate_sensitivity
		if not tactical:
			pitch = clampf(pitch - event.relative.y * pitch_sensitivity, -75.0, -28.0)
	elif event.is_action_pressed("camera_rotate_left", false):
		_tween_yaw(45.0)
	elif event.is_action_pressed("camera_rotate_right", false):
		_tween_yaw(-45.0)
	elif event.is_action_pressed("camera_zoom_in", false):
		_zoom(-zoom_step)
	elif event.is_action_pressed("camera_zoom_out", false):
		_zoom(zoom_step)
	elif event.is_action_pressed("camera_recenter", false):
		snap_to_selected(party_anchor if party_anchor != Vector3.ZERO else follow_point)
	elif event.is_action_pressed("camera_tactical", false):
		_toggle_tactical()
	elif event is InputEventKey and event.pressed and event.keycode == KEY_SPACE:
		recenter_combat()

func _ensure_camera_actions() -> void:
	_bind_action("camera_rotate_left", [KEY_Q, KEY_DELETE])
	_bind_action("camera_rotate_right", [KEY_E, KEY_END])
	_bind_action("camera_pan_left", [KEY_A, KEY_LEFT])
	_bind_action("camera_pan_right", [KEY_D, KEY_RIGHT])
	_bind_action("camera_pan_forward", [KEY_W, KEY_UP])
	_bind_action("camera_pan_back", [KEY_S, KEY_DOWN])
	_bind_action("camera_zoom_in", [KEY_PAGEUP])
	_bind_action("camera_zoom_out", [KEY_PAGEDOWN])
	_bind_action("camera_recenter", [KEY_HOME])
	_bind_action("camera_tactical", [KEY_O])

func _bind_action(action: String, keys: Array) -> void:
	if not InputMap.has_action(action):
		InputMap.add_action(action)
	if InputMap.action_get_events(action).is_empty():
		for key in keys:
			var event := InputEventKey.new()
			event.keycode = key
			event.physical_keycode = key
			InputMap.action_add_event(action, event)

func _load_camera_settings() -> void:
	var cfg := ConfigFile.new()
	var loaded := cfg.load("user://hexcore_settings.cfg") == OK
	if not loaded:
		cfg.set_value("settings", "camera_rotate_sensitivity", rotate_sensitivity)
		cfg.set_value("settings", "camera_pitch_sensitivity", pitch_sensitivity)
		cfg.set_value("settings", "camera_pan_speed", pan_speed)
		cfg.set_value("settings", "camera_zoom_step", zoom_step)
		cfg.set_value("settings", "edge_pan", edge_pan_enabled)
		cfg.save("user://hexcore_settings.cfg")
		return
	rotate_sensitivity = float(cfg.get_value("settings", "camera_rotate_sensitivity", rotate_sensitivity))
	pitch_sensitivity = float(cfg.get_value("settings", "camera_pitch_sensitivity", pitch_sensitivity))
	pan_speed = float(cfg.get_value("settings", "camera_pan_speed", pan_speed))
	zoom_step = float(cfg.get_value("settings", "camera_zoom_step", zoom_step))
	edge_pan_enabled = bool(cfg.get_value("settings", "edge_pan", edge_pan_enabled))
	var dirty := false
	for key in ["camera_rotate_sensitivity", "camera_pitch_sensitivity", "camera_pan_speed", "camera_zoom_step", "edge_pan"]:
		if not cfg.has_section_key("settings", key):
			dirty = true
			break
	if dirty:
		cfg.set_value("settings", "camera_rotate_sensitivity", rotate_sensitivity)
		cfg.set_value("settings", "camera_pitch_sensitivity", pitch_sensitivity)
		cfg.set_value("settings", "camera_pan_speed", pan_speed)
		cfg.set_value("settings", "camera_zoom_step", zoom_step)
		cfg.set_value("settings", "edge_pan", edge_pan_enabled)
		cfg.save("user://hexcore_settings.cfg")

func _tween_yaw(delta_yaw: float) -> void:
	if rotate_tween != null and rotate_tween.is_valid():
		rotate_tween.kill()
	rotate_tween = create_tween()
	rotate_tween.tween_property(self, "yaw", yaw + delta_yaw, 0.22).set_trans(Tween.TRANS_SINE).set_ease(Tween.EASE_OUT)

func _zoom(delta_distance: float) -> void:
	var max_distance := zoom_max
	if not overview_mode:
		max_distance = maxf(zoom_max, combat_max_distance)
	distance = clampf(distance + delta_distance, zoom_min, max_distance)
	framing_combat = false
	tactical = false

func _toggle_tactical() -> void:
	if tactical:
		pitch = saved_pitch
		distance = saved_distance
		tactical = false
		return
	saved_pitch = pitch
	saved_distance = distance
	pitch = -82.0
	if overview_mode:
		distance = clampf(distance + 6.0, zoom_min, zoom_max)
	tactical = true
	framing_combat = false

func rotate_shot(delta_yaw: float) -> void:
	yaw += delta_yaw
	_apply_camera()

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

func _edge_pan_vector(delta: float) -> Vector3:
	if not edge_pan_enabled:
		if edge_pan_dir != Vector2.ZERO:
			edge_pan_dir = Vector2.ZERO
			_restore_cursor()
		edge_hold = 0.0
		return Vector3.ZERO
	var hovered := get_viewport().gui_get_hovered_control()
	if hovered != null:
		edge_hold = 0.0
		if edge_pan_dir != Vector2.ZERO:
			edge_pan_dir = Vector2.ZERO
			_restore_cursor()
		return Vector3.ZERO
	var mouse := get_viewport().get_mouse_position()
	var size := get_viewport().get_visible_rect().size
	var dir := Vector2.ZERO
	if mouse.x <= EDGE:
		dir.x -= 1.0
	elif mouse.x >= size.x - EDGE:
		dir.x += 1.0
	if mouse.y <= EDGE:
		dir.y -= 1.0
	elif mouse.y >= size.y - EDGE:
		dir.y += 1.0
	if dir == Vector2.ZERO:
		edge_hold = 0.0
		if edge_pan_dir != Vector2.ZERO:
			edge_pan_dir = Vector2.ZERO
			_restore_cursor()
		return Vector3.ZERO
	edge_hold += delta
	if edge_hold < edge_pan_delay:
		return Vector3.ZERO
	if dir != edge_pan_dir:
		edge_pan_dir = dir
		_show_pan_cursor(dir)
	return Vector3(dir.x, 0.0, dir.y)

func _clamp_focus() -> void:
	global_position.x = clampf(global_position.x, area_min.x, area_max.x)
	global_position.z = clampf(global_position.z, area_min.z, area_max.z)
	if not overview_mode and party_anchor != Vector3.ZERO and leash_radius > 0.0:
		var offset := Vector3(global_position.x - party_anchor.x, 0.0, global_position.z - party_anchor.z)
		if offset.length() > leash_radius:
			var leashed := party_anchor + offset.normalized() * leash_radius
			global_position.x = clampf(leashed.x, area_min.x, area_max.x)
			global_position.z = clampf(leashed.z, area_min.z, area_max.z)
	follow_point.x = clampf(follow_point.x, area_min.x, area_max.x)
	follow_point.z = clampf(follow_point.z, area_min.z, area_max.z)

func _show_pan_cursor(dir: Vector2) -> void:
	var key := "%d:%d" % [int(signf(dir.x)), int(signf(dir.y))]
	if not pan_cursors.has(key):
		pan_cursors[key] = _make_pan_cursor(dir)
	Input.set_custom_mouse_cursor(pan_cursors[key], Input.CURSOR_ARROW, Vector2(16, 16))

func _restore_cursor() -> void:
	Input.set_custom_mouse_cursor(null)

func _make_pan_cursor(dir: Vector2) -> ImageTexture:
	var image := Image.create(32, 32, false, Image.FORMAT_RGBA8)
	image.fill(Color(0, 0, 0, 0))
	var ink := Color(0.98, 0.92, 0.72, 1)
	var outline := Color(0.08, 0.06, 0.04, 1)
	var tip := Vector2(16, 16) + dir.normalized() * 12.0
	_stamp_arrow(image, tip, dir.normalized(), outline, 3)
	_stamp_arrow(image, tip, dir.normalized(), ink, 2)
	return ImageTexture.create_from_image(image)

func _stamp_arrow(image: Image, tip: Vector2, dir: Vector2, color: Color, radius: int) -> void:
	var back := tip - dir * 14.0
	for i in 15:
		var point := back.lerp(tip, float(i) / 14.0)
		_stamp_dot(image, point, color, radius)
	var side := Vector2(-dir.y, dir.x)
	for i in 7:
		var wing := tip - dir * float(i) + side * float(i) * 0.7
		var wing_b := tip - dir * float(i) - side * float(i) * 0.7
		_stamp_dot(image, wing, color, radius)
		_stamp_dot(image, wing_b, color, radius)

func _stamp_dot(image: Image, point: Vector2, color: Color, radius: int) -> void:
	var cx := int(round(point.x))
	var cy := int(round(point.y))
	for y in range(cy - radius, cy + radius + 1):
		for x in range(cx - radius, cx + radius + 1):
			if x < 0 or y < 0 or x >= 32 or y >= 32:
				continue
			if Vector2(x - cx, y - cy).length() <= float(radius):
				image.set_pixel(x, y, color)
