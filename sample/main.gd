extends Node3D

const CELL := 2.0
const SPELL_NAMES := {
	"srd51.fire_bolt": "Fire Bolt",
	"srd51.magic_missile": "Magic Missile",
	"srd51.cure_wounds": "Cure Wounds",
	"srd51.burning_hands": "Burning Hands",
	"srd51.sacred_flame": "Sacred Flame",
	"srd51.bless": "Bless",
	"srd51.shield": "Shield",
	"srd51.detect_magic": "Detect Magic",
}

var encounter
var state: Dictionary = {}
var mode := "move"
var selected_attack := ""
var selected_spell := ""
var reachable: Array = []
var hover_cell := Vector2i(-1, -1)
var last_overlay_key := ""
var busy := false
var last_turn := ""
var seed_value := 42
var headless := false

var camera_rig: Node3D
var occluders: Array = []
var camera_fade: Dictionary = {}
var units: Dictionary = {}
var overlays: Node3D
var vfx_root: Node3D
var hover_label: Label3D
var lights_root: Node3D
var fog_root: Node3D
var zone_root: Node3D
var nav_region: NavigationRegion3D
var player_id := "player-1"
var coop := false
var coop_role := ""
var coop_smoke := false
var coop_port := 7777
var coop_address := "127.0.0.1"
var session
var codec
var transport
var client_state: Dictionary = {}
var peer_players: Dictionary = {}
var rejoin_token := ""
var lobby_panel: PanelContainer
var lobby_label: Label
var coop_ready_sent := false
var smoke_started_ms := 0

var status_label: Label
var mode_label: Label
var turn_bar: HBoxContainer
var hotbar: HBoxContainer
var resource_label: Label
var log_box: RichTextLabel
var dice_box: RichTextLabel
var log_scroll: ScrollContainer
var dice_scroll: ScrollContainer
var hud: CanvasLayer
var float_layer: CanvasLayer
var floaters: Array = []
var combat_events_seen := 0
var last_event_target := ""
var last_click_target_id := ""
var floater_hp_before: Dictionary = {}
var floater_ids_used: Dictionary = {}
var reaction_panel: PanelContainer
var reaction_label: Label

func _ready() -> void:
	headless = DisplayServer.get_name() == "headless"
	DisplayServer.window_set_title("Hexcore Sample")
	_parse_coop_args()
	if _wants_creation():
		get_tree().change_scene_to_file.call_deferred("res://creation.tscn")
		return
	_build_world()
	_build_hud()
	if coop:
		_start_coop()
		return
	encounter = HexcoreEncounter.new()
	var started: Dictionary = encounter.start_sample(_data_root(), seed_value)
	if not started.get("ok", false):
		status_label.text = "Failed to start: %s" % started.get("error", "unknown")
		push_error(status_label.text)
		return
	_refresh(false)
	combat_events_seen = encounter.get_combat_log().size()
	print("HEXCORE_SAMPLE_READY")
	if headless:
		_headless_smoke()
		get_tree().quit()

func _wants_creation() -> bool:
	for arg in OS.get_cmdline_user_args():
		if arg == "--create" or arg == "--creation-smoke":
			return true
	return false

func _data_root() -> String:
	return ProjectSettings.globalize_path("res://").path_join("..").path_join("data").simplify_path()

func _build_world() -> void:
	var env := WorldEnvironment.new()
	var environment := Environment.new()
	environment.background_mode = Environment.BG_COLOR
	environment.background_color = Color(0.012, 0.014, 0.02)
	environment.ambient_light_source = Environment.AMBIENT_SOURCE_COLOR
	environment.ambient_light_color = Color(0.08, 0.09, 0.12)
	environment.ambient_light_energy = 0.18
	environment.fog_enabled = true
	environment.fog_light_color = Color(0.04, 0.045, 0.06)
	environment.fog_density = 0.028
	environment.tonemap_mode = Environment.TONE_MAPPER_FILMIC
	environment.glow_enabled = true
	environment.glow_intensity = 0.35
	env.environment = environment
	add_child(env)

	var sun := DirectionalLight3D.new()
	sun.rotation_degrees = Vector3(-48.0, 36.0, 0.0)
	sun.light_energy = 0.12
	sun.light_color = Color(1.0, 0.9, 0.75)
	sun.shadow_enabled = true
	add_child(sun)

	camera_rig = Node3D.new()
	camera_rig.name = "CameraRig"
	camera_rig.set_script(load("res://camera_rig.gd"))
	add_child(camera_rig)
	camera_fade = _load_camera_fade()

	overlays = Node3D.new()
	add_child(overlays)
	vfx_root = Node3D.new()
	add_child(vfx_root)
	lights_root = Node3D.new()
	add_child(lights_root)
	fog_root = Node3D.new()
	add_child(fog_root)
	zone_root = Node3D.new()
	add_child(zone_root)
	hover_label = Label3D.new()
	hover_label.billboard = BaseMaterial3D.BILLBOARD_ENABLED
	hover_label.font_size = 36
	hover_label.visible = false
	add_child(hover_label)

func _build_board(width: int, height: int, blocked: Dictionary, difficult: Dictionary) -> void:
	if has_node("Board"):
		return
	var board := Node3D.new()
	board.name = "Board"
	add_child(board)

	var ground := StaticBody3D.new()
	ground.collision_layer = 1
	ground.collision_mask = 0
	var ground_mesh := MeshInstance3D.new()
	var plane := BoxMesh.new()
	plane.size = Vector3(width * CELL + 6.0, 0.3, height * CELL + 6.0)
	ground_mesh.mesh = plane
	ground_mesh.position = Vector3(width * CELL * 0.5, -0.16, height * CELL * 0.5)
	ground_mesh.material_override = _mat(Color(0.16, 0.15, 0.14), 0.9)
	ground.add_child(ground_mesh)
	var ground_shape := CollisionShape3D.new()
	var box := BoxShape3D.new()
	box.size = plane.size
	ground_shape.shape = box
	ground_shape.position = ground_mesh.position
	ground.add_child(ground_shape)
	board.add_child(ground)

	for y in height:
		for x in width:
			var tile := MeshInstance3D.new()
			var tile_mesh := BoxMesh.new()
			tile_mesh.size = Vector3(CELL - 0.08, 0.06, CELL - 0.08)
			tile.mesh = tile_mesh
			tile.position = _cell_world(x, y) + Vector3(0.0, 0.02, 0.0)
			var color := Color(0.27, 0.26, 0.24)
			if blocked.has(Vector2i(x, y)):
				color = Color(0.12, 0.12, 0.13)
			elif difficult.has(Vector2i(x, y)):
				color = Color(0.28, 0.2, 0.12)
			tile.material_override = _mat(color, 0.88)
			tile.set_meta("cell", Vector2i(x, y))
			board.add_child(tile)
			if blocked.has(Vector2i(x, y)):
				board.add_child(_wall_block(_cell_world(x, y)))
			elif difficult.has(Vector2i(x, y)):
				board.add_child(_rubble(_cell_world(x, y), x * 3 + y))
	_build_navmesh(width, height, blocked)
	_spawn_lights()

	# Ruin walls around the encounter so the board reads as a dungeon room.
	_add_wall(board, Vector3(width * CELL * 0.5, 1.3, -1.4), Vector3(width * CELL + 4.0, 2.6, 0.6))
	_add_wall(board, Vector3(width * CELL * 0.5, 1.3, height * CELL + 1.4), Vector3(width * CELL + 4.0, 2.6, 0.6))
	_add_wall(board, Vector3(-1.4, 1.3, height * CELL * 0.5), Vector3(0.6, 2.6, height * CELL + 4.0))
	_add_wall(board, Vector3(width * CELL + 1.4, 1.3, height * CELL * 0.5), Vector3(0.6, 2.6, height * CELL + 4.0))

func _wall_block(pos: Vector3) -> Node3D:
	var root := Node3D.new()
	root.position = pos
	var wall := MeshInstance3D.new()
	var mesh := BoxMesh.new()
	mesh.size = Vector3(CELL - 0.05, 2.4, CELL - 0.05)
	wall.mesh = mesh
	wall.position = Vector3(0.0, 1.2, 0.0)
	wall.material_override = _mat(Color(0.14, 0.13, 0.12), 0.9)
	wall.set_meta("occluder", true)
	occluders.append(wall)
	root.add_child(wall)
	return root

func _obstacle(pos: Vector3, seed: int) -> Node3D:
	var root := Node3D.new()
	root.position = pos
	var pillar := MeshInstance3D.new()
	var mesh := CylinderMesh.new()
	mesh.top_radius = 0.38 + float(seed % 3) * 0.05
	mesh.bottom_radius = 0.5
	mesh.height = 2.2 + float(seed % 2) * 0.4
	pillar.mesh = mesh
	pillar.position = Vector3(0.0, mesh.height * 0.5, 0.0)
	pillar.material_override = _mat(Color(0.33, 0.32, 0.3), 0.8)
	root.add_child(pillar)
	return root

func _rubble(pos: Vector3, seed: int) -> Node3D:
	var root := Node3D.new()
	root.position = pos
	for i in 3:
		var rock := MeshInstance3D.new()
		var mesh := SphereMesh.new()
		mesh.radius = 0.18 + float((seed + i) % 3) * 0.05
		mesh.height = mesh.radius * 1.3
		rock.mesh = mesh
		rock.position = Vector3(-0.4 + i * 0.35, 0.12, -0.25 + float((seed + i) % 2) * 0.4)
		rock.material_override = _mat(Color(0.3, 0.22, 0.14), 0.95)
		root.add_child(rock)
	return root

func _add_wall(board: Node3D, pos: Vector3, size: Vector3) -> void:
	var wall := MeshInstance3D.new()
	var mesh := BoxMesh.new()
	mesh.size = size
	wall.mesh = mesh
	wall.position = pos
	wall.material_override = _mat(Color(0.2, 0.19, 0.18), 0.92)
	wall.set_meta("occluder", true)
	occluders.append(wall)
	board.add_child(wall)

func _build_hud() -> void:
	hud = CanvasLayer.new()
	add_child(hud)
	var root := Control.new()
	root.set_anchors_preset(Control.PRESET_FULL_RECT)
	root.mouse_filter = Control.MOUSE_FILTER_IGNORE
	hud.add_child(root)

	status_label = Label.new()
	status_label.position = Vector2(20, 10)
	status_label.add_theme_font_size_override("font_size", 18)
	root.add_child(status_label)

	mode_label = Label.new()
	mode_label.position = Vector2(20, 34)
	mode_label.add_theme_font_size_override("font_size", 16)
	mode_label.add_theme_color_override("font_color", Color(0.95, 0.82, 0.4))
	root.add_child(mode_label)

	turn_bar = HBoxContainer.new()
	turn_bar.position = Vector2(20, 60)
	turn_bar.add_theme_constant_override("separation", 8)
	root.add_child(turn_bar)

	float_layer = CanvasLayer.new()
	float_layer.layer = 30
	add_child(float_layer)

	var side := PanelContainer.new()
	side.set_anchors_preset(Control.PRESET_RIGHT_WIDE)
	side.anchor_left = 1.0
	side.anchor_right = 1.0
	side.anchor_top = 0.0
	side.anchor_bottom = 1.0
	side.offset_left = -430
	side.offset_right = -16
	side.offset_top = 148
	side.offset_bottom = -148
	side.clip_contents = true
	side.mouse_filter = Control.MOUSE_FILTER_STOP
	root.add_child(side)
	var side_box := VBoxContainer.new()
	side_box.add_theme_constant_override("separation", 8)
	side.add_child(side_box)
	var log_title := Label.new()
	log_title.text = "Combat log"
	log_title.add_theme_font_size_override("font_size", 18)
	side_box.add_child(log_title)
	log_scroll = ScrollContainer.new()
	log_scroll.size_flags_vertical = Control.SIZE_EXPAND_FILL
	log_scroll.size_flags_stretch_ratio = 1.4
	log_scroll.horizontal_scroll_mode = ScrollContainer.SCROLL_MODE_DISABLED
	side_box.add_child(log_scroll)
	log_box = RichTextLabel.new()
	log_box.bbcode_enabled = true
	log_box.fit_content = true
	log_box.scroll_active = false
	log_box.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	log_box.add_theme_font_size_override("normal_font_size", 18)
	log_box.add_theme_font_size_override("bold_font_size", 18)
	log_scroll.add_child(log_box)
	var dice_title := Label.new()
	dice_title.text = "Dice"
	dice_title.add_theme_font_size_override("font_size", 18)
	side_box.add_child(dice_title)
	dice_scroll = ScrollContainer.new()
	dice_scroll.size_flags_vertical = Control.SIZE_EXPAND_FILL
	dice_scroll.horizontal_scroll_mode = ScrollContainer.SCROLL_MODE_DISABLED
	side_box.add_child(dice_scroll)
	dice_box = RichTextLabel.new()
	dice_box.bbcode_enabled = false
	dice_box.fit_content = true
	dice_box.scroll_active = false
	dice_box.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	dice_box.add_theme_font_size_override("normal_font_size", 17)
	dice_scroll.add_child(dice_box)
	get_viewport().size_changed.connect(_scroll_logs_to_end)

	var bottom := PanelContainer.new()
	bottom.set_anchors_preset(Control.PRESET_BOTTOM_WIDE)
	bottom.anchor_top = 1.0
	bottom.anchor_bottom = 1.0
	bottom.offset_top = -132
	bottom.offset_bottom = -12
	bottom.offset_left = 16
	bottom.offset_right = -446
	bottom.mouse_filter = Control.MOUSE_FILTER_STOP
	root.add_child(bottom)
	var bottom_box := VBoxContainer.new()
	bottom.add_child(bottom_box)
	resource_label = Label.new()
	bottom_box.add_child(resource_label)
	hotbar = HBoxContainer.new()
	hotbar.add_theme_constant_override("separation", 6)
	bottom_box.add_child(hotbar)

	reaction_panel = PanelContainer.new()
	reaction_panel.visible = false
	reaction_panel.set_anchors_preset(Control.PRESET_CENTER)
	reaction_panel.offset_left = -220
	reaction_panel.offset_right = 220
	reaction_panel.offset_top = -70
	reaction_panel.offset_bottom = 70
	reaction_panel.mouse_filter = Control.MOUSE_FILTER_STOP
	root.add_child(reaction_panel)
	var reaction_box := VBoxContainer.new()
	reaction_panel.add_child(reaction_box)
	reaction_label = Label.new()
	reaction_label.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	reaction_box.add_child(reaction_label)
	var reaction_buttons := HBoxContainer.new()
	reaction_buttons.alignment = BoxContainer.ALIGNMENT_CENTER
	reaction_box.add_child(reaction_buttons)
	var accept := Button.new()
	accept.text = "Use reaction"
	accept.pressed.connect(func(): _answer_reaction(true))
	reaction_buttons.add_child(accept)
	var decline := Button.new()
	decline.text = "Decline"
	decline.pressed.connect(func(): _answer_reaction(false))
	reaction_buttons.add_child(decline)

func _headless_smoke() -> void:
	if str(state.get("mode", "")) == "exploration":
		encounter.submit_explore_move(str(state.get("leader", "fighter")), player_id, 22.0, 12.5)
		encounter.advance_exploration(0.4)
		_refresh(false)
	var current := str(state.get("current", ""))
	if str(state.get("current_side", "")) == "party" and current != "":
		encounter.submit_simple(current, "dodge")
		encounter.submit_simple(current, "end_turn")
	var guard := 0
	while str(encounter.get_state().get("current_side", "")) == "enemy" and guard < 8:
		encounter.run_ai()
		_resolve_pending_reactions()
		guard += 1
	_resolve_pending_reactions()
	_refresh(false)
	combat_events_seen = encounter.get_combat_log().size()
	print("HEXCORE_SAMPLE_SMOKE_OK")

func _resolve_pending_reactions() -> void:
	var safety := 0
	while bool(encounter.get_state().get("pending_reaction", {}).get("active", false)) and safety < 8:
		var pending: Dictionary = encounter.get_state().get("pending_reaction", {})
		encounter.submit_reaction(str(pending.get("reactor", "")), true)
		safety += 1

func _refresh(animate: bool) -> void:
	var previous := state.duplicate(true)
	state = _live_state()
	var width := int(state.get("width", 0))
	var height := int(state.get("height", 0))
	if width <= 0 or height <= 0:
		_rebuild_lobby()
		return
	_build_board(width, height, _cell_set(state.get("blocked", [])), _cell_set(state.get("difficult", [])))
	_rebuild_lobby()
	var current := str(state.get("current", ""))
	if current != last_turn:
		mode = "move"
		selected_attack = ""
		selected_spell = ""
		last_turn = current
	reachable = []
	if not coop and encounter != null and current != "":
		reachable = encounter.get_reachable(current)
	_sync_units(previous, animate)
	_update_fog()
	_update_zone_ring()
	_rebuild_hud()
	_update_reaction_prompt()
	last_overlay_key = ""
	_update_overlays()
	_follow_active()
	if bool(state.get("pending_reaction", {}).get("active", false)):
		return
	if not coop and str(state.get("current_side", "")) == "enemy" and not state.get("finished", false) and not headless:
		call_deferred("_run_enemy")

func _run_enemy() -> void:
	if busy or str(encounter.get_state().get("current_side", "")) != "enemy":
		return
	busy = true
	var before: Dictionary = encounter.get_state()
	encounter.run_ai()
	var after: Dictionary = encounter.get_state()
	if bool(after.get("pending_reaction", {}).get("active", false)):
		await _present_transition(before, after)
		busy = false
		_refresh(false)
		return
	await _present_transition(before, after)
	busy = false
	_refresh(false)

func _sync_units(previous: Dictionary, animate: bool) -> void:
	var seen := {}
	for actor in state.get("actors", []):
		var id := str(actor.get("id", ""))
		seen[id] = true
		if not units.has(id):
			var figure := Node3D.new()
			figure.set_script(load("res://unit_figure.gd"))
			add_child(figure)
			figure.setup(id, str(actor.get("side", "party")), actor)
			figure.position = _cell_world(int(actor.get("x", 0)), int(actor.get("y", 0)))
			units[id] = figure
		var figure: Node3D = units[id]
		var dest := _actor_world_pos(actor)
		if coop and not _owns_actor(id) and figure.position.distance_to(dest) > 0.05:
			figure.position = figure.position.lerp(dest, 0.28)
			if figure.has_method("set_moving"):
				figure.set_moving(true)
		elif animate and not headless and figure.position.distance_to(dest) > 0.05:
			_tween_unit(figure, dest)
		elif not animate or headless:
			figure.position = dest
			if figure.has_method("set_moving"):
				figure.set_moving(false)
		var visible := bool(actor.get("visible", true)) or str(actor.get("side", "")) == "party"
		figure.visible = visible or int(actor.get("hp", 0)) <= 0 and str(actor.get("side", "")) == "party"
		if str(actor.get("side", "")) == "enemy":
			figure.visible = visible
		figure.apply_state(actor, id == str(state.get("current", "")) or id == str(state.get("leader", "")))
	for id in units.keys():
		if not seen.has(id):
			units[id].queue_free()
			units.erase(id)

func _present_transition(before: Dictionary, after: Dictionary) -> void:
	state = after
	for actor in after.get("actors", []):
		var id := str(actor.get("id", ""))
		if not units.has(id):
			continue
		var dest := _cell_world(int(actor.get("x", 0)), int(actor.get("y", 0)))
		var figure: Node3D = units[id]
		if figure.position.distance_to(dest) > 0.05:
			await _tween_unit(figure, dest)
		elif figure.has_method("set_moving"):
			figure.set_moving(false)
		figure.apply_state(actor, id == str(after.get("current", "")))
	_consume_combat_events(before)
	_play_log_vfx(before, after)
	_rebuild_hud()

func _tween_unit(figure: Node3D, dest: Vector3) -> void:
	if figure.has_method("set_moving"):
		figure.set_moving(true)
	var tween := create_tween()
	tween.tween_property(figure, "position", dest, 0.28).set_trans(Tween.TRANS_SINE)
	await tween.finished
	if figure.has_method("set_moving"):
		figure.set_moving(false)

func _consume_combat_events(before: Dictionary) -> void:
	if headless:
		combat_events_seen = _combat_log().size()
		return
	floater_hp_before = {}
	floater_ids_used = {}
	for actor in before.get("actors", []):
		floater_hp_before[str(actor.get("id", ""))] = int(actor.get("hp", 0))
	var lines: Array = _combat_log()
	while combat_events_seen < lines.size():
		_present_combat_line(str(lines[combat_events_seen]))
		combat_events_seen += 1

func _present_combat_line(line: String) -> void:
	if line.contains(" attacks ") or line.contains(" opportunity-attacks ") or line.contains(" casts "):
		last_event_target = _target_name_from_line(line)
		_play_unit_action(line)
		if line.ends_with("MISS") or line.contains(" MISS"):
			_spawn_floater_for(last_event_target, "Miss", Color(0.92, 0.92, 0.96), false)
		return
	if line.contains(" takes ") and line.contains(" damage"):
		var target_name := line.get_slice(" takes ", 0)
		var amount := line.get_slice(" takes ", 1).get_slice(" ", 0)
		_spawn_floater_for(target_name, "-" + amount, Color(1.0, 0.28, 0.22), true)
		_play_unit_hit(target_name)
		return
	if line.contains(" heals ") and line.contains(" HP"):
		var healed := line.get_slice(" heals ", 1).get_slice(" for ", 0)
		var amount := line.get_slice(" for ", 1).get_slice(" ", 0)
		_spawn_floater_for(healed, "+" + amount, Color(0.35, 0.95, 0.45), true)

func _play_unit_action(line: String) -> void:
	var actor_name := line.get_slice(" ", 0)
	if line.contains(" casts "):
		actor_name = line.get_slice(" casts ", 0)
	elif line.contains(" opportunity-attacks "):
		actor_name = line.get_slice(" opportunity-attacks ", 0)
	elif line.contains(" attacks "):
		actor_name = line.get_slice(" attacks ", 0)
	var figure := _figure_named(actor_name)
	if figure == null:
		return
	if line.contains(" casts ") and figure.has_method("play_cast"):
		figure.play_cast()
	elif figure.has_method("play_attack"):
		figure.play_attack()

func _play_unit_hit(actor_name: String) -> void:
	var figure := _figure_named(actor_name)
	if figure != null and figure.has_method("play_hit"):
		figure.play_hit()

func _figure_named(actor_name: String) -> Node3D:
	for actor in state.get("actors", []):
		if str(actor.get("name", "")) == actor_name or str(actor.get("id", "")) == actor_name:
			var id := str(actor.get("id", ""))
			if units.has(id):
				return units[id]
	return null

func _target_name_from_line(line: String) -> String:
	if line.contains(" casts ") and line.contains(" at "):
		return line.get_slice(" at ", 1).get_slice(":", 0)
	if line.contains(" opportunity-attacks "):
		return line.get_slice(" opportunity-attacks ", 1).get_slice(" with ", 0)
	if line.contains(" attacks "):
		return line.get_slice(" attacks ", 1).get_slice(" with ", 0)
	return last_event_target

func _spawn_floater_for(actor_name: String, text: String, color: Color, prefer_hp_change: bool) -> void:
	var actor := _actor_for_floater(actor_name, prefer_hp_change)
	if actor.is_empty():
		return
	var actor_id := str(actor.get("id", ""))
	floater_ids_used[actor_id] = true
	var world := _floater_world(actor)
	var screen_label := Label.new()
	screen_label.text = text
	screen_label.mouse_filter = Control.MOUSE_FILTER_IGNORE
	screen_label.add_theme_font_size_override("font_size", 36)
	screen_label.add_theme_color_override("font_color", color)
	screen_label.add_theme_color_override("font_outline_color", Color(0.02, 0.02, 0.03))
	screen_label.add_theme_constant_override("outline_size", 10)
	screen_label.z_index = 20
	float_layer.add_child(screen_label)
	floaters.append({
		"screen_label": screen_label,
		"world": world,
		"age": 0.0,
		"color": color,
	})
	_place_floater(floaters.back())

func _floater_world(actor: Dictionary) -> Vector3:
	var actor_id := str(actor.get("id", ""))
	if units.has(actor_id):
		var figure: Node3D = units[actor_id]
		return figure.global_position + Vector3(0.0, 2.55, 0.0)
	return _cell_world(int(actor.get("x", 0)), int(actor.get("y", 0))) + Vector3(0.0, 2.55, 0.0)

func _active_camera() -> Camera3D:
	var viewport_camera := get_viewport().get_camera_3d()
	if viewport_camera != null:
		return viewport_camera
	if camera_rig != null and camera_rig.get("camera") != null:
		return camera_rig.camera
	return null

func _place_floater(floater: Dictionary) -> void:
	var camera := _active_camera()
	var label: Label = floater["screen_label"]
	if camera == null:
		label.visible = false
		return
	var world: Vector3 = floater["world"]
	if camera.is_position_behind(world):
		label.visible = false
		return
	var screen := camera.unproject_position(world)
	var view := get_viewport().get_visible_rect().size
	var width := maxf(label.size.x, 48.0)
	var height := maxf(label.size.y, 40.0)
	label.position = screen - Vector2(width * 0.5, height)
	label.visible = screen.x >= -40.0 and screen.y >= -40.0 and screen.x <= view.x + 40.0 and screen.y <= view.y + 40.0

func _update_floaters(delta: float) -> void:
	var kept: Array = []
	for floater in floaters:
		floater["age"] = float(floater["age"]) + delta
		var age := float(floater["age"])
		var screen_label: Label = floater["screen_label"]
		if age >= 1.0:
			screen_label.queue_free()
			continue
		var world: Vector3 = floater["world"]
		world.y += delta * 0.85
		floater["world"] = world
		_place_floater(floater)
		var color: Color = floater["color"]
		color.a = 1.0 - age
		screen_label.add_theme_color_override("font_color", color)
		screen_label.modulate = Color(1, 1, 1, color.a)
		kept.append(floater)
	floaters = kept

func _actor_for_floater(actor_name: String, prefer_hp_change: bool) -> Dictionary:
	var matches: Array = []
	for actor in state.get("actors", []):
		if str(actor.get("name", "")) == actor_name:
			matches.append(actor)
	if matches.is_empty():
		return {}
	if prefer_hp_change:
		for actor in matches:
			var actor_id := str(actor.get("id", ""))
			if floater_ids_used.has(actor_id):
				continue
			if int(actor.get("hp", 0)) != int(floater_hp_before.get(actor_id, actor.get("hp", 0))):
				return actor
	if last_click_target_id != "":
		for actor in matches:
			if str(actor.get("id", "")) == last_click_target_id:
				return actor
	if matches.size() == 1:
		return matches[0]
	var hovered := _actor_at(hover_cell)
	if not hovered.is_empty() and str(hovered.get("name", "")) == actor_name:
		return hovered
	return matches[0]

func _play_log_vfx(before: Dictionary, after: Dictionary) -> void:
	if headless:
		return
	var old_log: Array = before.get("log_size", [])
	var lines: Array = _combat_log()
	if lines.is_empty():
		return
	var last := str(lines.back())
	if last.contains("Fire Bolt") or last.contains("Magic Missile"):
		_spawn_projectile(last.contains("Magic Missile"))
	elif last.contains("Sacred Flame"):
		_flash_current_target(Color(1.0, 0.9, 0.4))
	elif last.contains("Burning Hands"):
		_cone_burst()
	elif last.contains("HIT") or last.contains("attacks"):
		_flash_current_target(Color(1.0, 1.0, 1.0))

func _spawn_projectile(missile: bool) -> void:
	var current := _current_actor()
	if current.is_empty():
		return
	var start := _cell_world(int(current.get("x", 0)), int(current.get("y", 0))) + Vector3(0, 1.2, 0)
	var target := _hovered_or_nearest_enemy()
	if target.is_empty():
		return
	var finish := _cell_world(int(target.get("x", 0)), int(target.get("y", 0))) + Vector3(0, 1.0, 0)
	var count := 3 if missile else 1
	for i in count:
		var shot := MeshInstance3D.new()
		var mesh := SphereMesh.new()
		mesh.radius = 0.12 if missile else 0.18
		mesh.height = mesh.radius * 2.0
		shot.mesh = mesh
		shot.material_override = _mat(Color(0.55, 0.75, 1.0) if missile else Color(1.0, 0.45, 0.12), 0.3)
		shot.position = start
		vfx_root.add_child(shot)
		var tween := create_tween()
		tween.tween_property(shot, "position", finish + Vector3(0.1 * i, 0.05 * i, 0.0), 0.28)
		tween.tween_callback(shot.queue_free)

func _flash_current_target(color: Color) -> void:
	var target := _hovered_or_nearest_enemy()
	if target.is_empty():
		return
	var light := OmniLight3D.new()
	light.light_color = color
	light.light_energy = 4.0
	light.omni_range = 4.0
	light.position = _cell_world(int(target.get("x", 0)), int(target.get("y", 0))) + Vector3(0, 1.2, 0)
	vfx_root.add_child(light)
	var tween := create_tween()
	tween.tween_property(light, "light_energy", 0.0, 0.35)
	tween.tween_callback(light.queue_free)

func _cone_burst() -> void:
	var current := _current_actor()
	if current.is_empty():
		return
	var particles := GPUParticles3D.new()
	particles.amount = 40
	particles.lifetime = 0.5
	particles.one_shot = true
	particles.emitting = true
	particles.position = _cell_world(int(current.get("x", 0)), int(current.get("y", 0))) + Vector3(0, 0.8, 0)
	var mat := ParticleProcessMaterial.new()
	mat.direction = Vector3(1, 0.2, 0)
	mat.spread = 28.0
	mat.initial_velocity_min = 3.0
	mat.initial_velocity_max = 6.0
	mat.color = Color(1.0, 0.4, 0.1)
	particles.process_material = mat
	var draw := SphereMesh.new()
	draw.radius = 0.08
	draw.height = 0.16
	particles.draw_pass_1 = draw
	vfx_root.add_child(particles)
	get_tree().create_timer(0.8).timeout.connect(particles.queue_free)

func _rebuild_hud() -> void:
	var current := str(state.get("current", ""))
	var play_mode := str(state.get("mode", "combat"))
	if play_mode == "exploration":
		status_label.text = "Exploration   Leader %s" % str(state.get("leader", ""))
	else:
		status_label.text = "Round %s   %s" % [
			state.get("round", 0),
			"Victory" if state.get("winner", "") == "party" else (
				"Defeat" if state.get("winner", "") == "enemy" else current
			)
		]
	mode_label.text = "Mode: %s" % _mode_caption()
	_rebuild_turn_bar()
	_rebuild_hotbar()
	_rebuild_log()

func _mode_caption() -> String:
	if str(state.get("mode", "")) == "exploration":
		return "Explore / click to walk"
	if mode == "attack":
		return selected_attack
	if mode == "cast":
		return str(SPELL_NAMES.get(selected_spell, selected_spell))
	return "Move"

func _rebuild_turn_bar() -> void:
	for child in turn_bar.get_children():
		turn_bar.remove_child(child)
		child.queue_free()
	var current := str(state.get("current", ""))
	for id in state.get("turn_order", []):
		var actor := _actor_in(state, str(id))
		if actor.is_empty() or not bool(actor.get("alive", true)) or int(actor.get("hp", 0)) <= 0 and str(actor.get("side", "")) != "party":
			continue
		if int(actor.get("hp", 0)) <= 0 and not bool(actor.get("alive", true)):
			continue
		var chip := PanelContainer.new()
		var box := VBoxContainer.new()
		chip.add_child(box)
		box.add_child(_initiative_portrait(actor, str(id) == current))
		var name := Label.new()
		name.text = str(actor.get("name", id))
		name.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
		box.add_child(name)
		var hp := Label.new()
		hp.text = "%s/%s" % [actor.get("hp", 0), actor.get("max_hp", 0)]
		hp.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
		box.add_child(hp)
		turn_bar.add_child(chip)

func _initiative_portrait(actor: Dictionary, active: bool) -> Control:
	var tint := str(actor.get("model_tint", ""))
	var fallback := Color(0.28, 0.5, 0.88) if str(actor.get("side", "")) == "party" else Color(0.75, 0.28, 0.24)
	var color: Color = fallback
	if tint != "":
		color = load("res://yaml_color.gd").parse(tint, fallback)
	if active:
		color = color.lightened(0.18)
	var frame := PanelContainer.new()
	frame.custom_minimum_size = Vector2(54, 54)
	var stack := Control.new()
	stack.custom_minimum_size = Vector2(54, 54)
	frame.add_child(stack)
	var swatch := ColorRect.new()
	swatch.color = color.darkened(0.35)
	swatch.set_anchors_preset(Control.PRESET_FULL_RECT)
	stack.add_child(swatch)
	var badge := ColorRect.new()
	badge.color = color
	badge.position = Vector2(8, 8)
	badge.size = Vector2(38, 38)
	stack.add_child(badge)
	var mark := Label.new()
	var caption := str(actor.get("name", actor.get("id", "?")))
	mark.text = caption.substr(0, 1).to_upper()
	mark.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	mark.vertical_alignment = VERTICAL_ALIGNMENT_CENTER
	mark.set_anchors_preset(Control.PRESET_FULL_RECT)
	stack.add_child(mark)
	return frame

func _rebuild_hotbar() -> void:
	for child in hotbar.get_children():
		hotbar.remove_child(child)
		child.queue_free()
	if str(state.get("mode", "")) == "exploration":
		resource_label.text = "Click ground to walk. Click a party member to lead. Darkvision shows in gray beyond torchlight."
		_add_hotbar_button("Short Rest", func():
			_submit_simple(_explore_actor_id(), "short_rest")
			_refresh(false)
		)
		_add_hotbar_button("Long Rest", func():
			_submit_simple(_explore_actor_id(), "long_rest")
			_refresh(false)
		)
		_add_hotbar_button("Spend Hit Die", func():
			_submit_simple(_explore_actor_id(), "spend_hit_die")
			_refresh(false)
		)
		_add_hotbar_button("Hide", func():
			_submit_simple(_explore_actor_id(), "hide")
			_refresh(false)
		)
		for actor in state.get("actors", []):
			if str(actor.get("side", "")) == "party":
				var captured := str(actor.get("id", ""))
				_add_hotbar_button("Lead " + str(actor.get("name", captured)), func():
					_submit_select_leader(captured)
					_refresh(false)
				)
		return
	var current := _current_actor()
	if current.is_empty():
		resource_label.text = ""
		return
	resource_label.text = "Action %s    Bonus %s    Move %s ft    Reaction %s" % [
		"ready" if current.get("action", false) else "spent",
		"ready" if current.get("bonus", false) else "spent",
		current.get("movement", 0),
		"ready" if current.get("reaction", false) else "spent",
	]
	if str(current.get("side", "")) != "party" or state.get("finished", false):
		return
	if coop and not _owns_actor(str(current.get("id", ""))):
		resource_label.text = "Waiting for %s" % str(current.get("name", current.get("id", "")))
		return
	_add_hotbar_button("Move", func(): _set_mode("move"))
	for info in current.get("attack_info", []):
		var captured := str(info.get("name", ""))
		_add_hotbar_button(captured, func():
			mode = "attack"
			selected_attack = captured
			_rebuild_hud()
			_update_overlays()
		)
	for spell_id in current.get("spells", []):
		var captured_spell := str(spell_id)
		_add_hotbar_button(str(SPELL_NAMES.get(captured_spell, captured_spell)), func():
			mode = "cast"
			selected_spell = captured_spell
			_rebuild_hud()
			_update_overlays()
		)
	_add_hotbar_button("Dash", func(): _simple("dash"))
	_add_hotbar_button("Disengage", func(): _simple("disengage"))
	_add_hotbar_button("Dodge", func(): _simple("dodge"))
	_add_hotbar_button("Hide", func(): _simple("hide"))
	_add_hotbar_button("Stand", func(): _simple("stand"))
	if str(current.get("id", "")) == "fighter":
		_add_hotbar_button("Second Wind", func(): _simple("second_wind"))
		_add_hotbar_button("Action Surge", func(): _simple("action_surge"))
	if str(current.get("id", "")) == "cleric":
		_add_hotbar_button("Turn Undead", func(): _simple("channel_divinity"))
	_add_hotbar_button("End Turn", func(): _simple("end_turn"))

func _add_hotbar_button(text: String, callback: Callable) -> void:
	var button := Button.new()
	button.text = text
	button.custom_minimum_size = Vector2(0, 36)
	button.pressed.connect(callback)
	hotbar.add_child(button)

func _set_mode(next: String) -> void:
	mode = next
	selected_spell = ""
	_rebuild_hud()
	_update_overlays()

func _update_reaction_prompt() -> void:
	if reaction_panel == null:
		return
	var pending: Dictionary = state.get("pending_reaction", {})
	var active := bool(pending.get("active", false))
	reaction_panel.visible = active and not headless
	if not active:
		return
	var kind := str(pending.get("kind", "reaction"))
	var reactor := str(pending.get("reactor", ""))
	var trigger := str(pending.get("trigger", ""))
	if kind == "opportunity_attack":
		reaction_label.text = "%s can make an opportunity attack against %s" % [reactor, trigger]
	elif kind == "shield":
		reaction_label.text = "%s can cast Shield" % reactor
	else:
		reaction_label.text = "%s can react" % reactor

func _answer_reaction(accept: bool) -> void:
	var pending: Dictionary = state.get("pending_reaction", {})
	if not bool(pending.get("active", false)):
		return
	_submit_reaction(str(pending.get("reactor", "")), accept)
	_refresh(false)
	if not coop and str(state.get("current_side", "")) == "enemy" and not bool(state.get("pending_reaction", {}).get("active", false)):
		call_deferred("_run_enemy")

func _simple(action: String) -> void:
	if busy:
		return
	var current := str(state.get("current", ""))
	var before := state.duplicate(true)
	var result: Dictionary = _submit_simple(current, action)
	if not result.get("ok", false):
		status_label.text = str(result.get("error", "failed"))
		return
	if headless:
		_refresh(false)
		return
	busy = true
	await _present_transition(before, _live_state())
	busy = false
	_refresh(false)

func _rebuild_log() -> void:
	var text := ""
	for line in _combat_log():
		text += str(line) + "\n"
	log_box.text = text
	log_box.custom_minimum_size.y = log_box.get_content_height()
	var dice_text := ""
	for entry in _dice_log():
		dice_text += "#%s  %s  %s = %s\n" % [
			entry.get("sequence", 0),
			entry.get("notation", ""),
			str(entry.get("dice", [])),
			entry.get("total", 0)
		]
	dice_box.text = dice_text
	dice_box.custom_minimum_size.y = dice_box.get_content_height()
	_scroll_logs_to_end()

func _scroll_logs_to_end() -> void:
	_scroll_logs_to_end_now()
	await get_tree().process_frame
	if log_box:
		log_box.custom_minimum_size.y = log_box.get_content_height()
	if dice_box:
		dice_box.custom_minimum_size.y = dice_box.get_content_height()
	_scroll_logs_to_end_now()
	await get_tree().process_frame
	_scroll_logs_to_end_now()

func _scroll_logs_to_end_now() -> void:
	if log_scroll:
		log_scroll.scroll_vertical = int(log_scroll.get_v_scroll_bar().max_value)
	if dice_scroll:
		dice_scroll.scroll_vertical = int(dice_scroll.get_v_scroll_bar().max_value)

func _process(delta: float) -> void:
	if coop:
		_coop_process(delta)
		if headless:
			return
		_update_floaters(delta)
		if not state.is_empty() and not busy:
			_update_hover()
		_fade_occluders()
		return
	if headless:
		return
	_update_floaters(delta)
	if state.is_empty() or busy:
		_fade_occluders()
		return
	if str(state.get("mode", "")) == "exploration" or _has_roamer():
		encounter.advance_exploration(delta)
		_refresh(false)
	_update_hover()
	_fade_occluders()

func _unhandled_input(event: InputEvent) -> void:
	if headless or busy or state.is_empty() or state.get("finished", false):
		return
	if event is InputEventMouseButton and event.pressed and event.button_index == MOUSE_BUTTON_LEFT:
		if str(state.get("mode", "")) == "exploration":
			_handle_explore_click()
			return
		if str(state.get("current_side", "")) != "party":
			return
		if coop and not _owns_actor(str(state.get("current", ""))):
			return
		_handle_click()

func _update_hover() -> void:
	var hit := _raycast()
	if hit.is_empty():
		hover_cell = Vector2i(-1, -1)
		hover_label.visible = false
		_update_overlays()
		return
	hover_cell = hit.get("cell", Vector2i(-1, -1))
	var key := "%s:%s:%s:%s" % [mode, selected_attack, selected_spell, hover_cell]
	if key != last_overlay_key:
		last_overlay_key = key
		_update_overlays()
	_update_hover_label(hit)

func _handle_explore_click() -> void:
	var hit := _raycast()
	if hit.is_empty():
		return
	var actor_id := str(hit.get("actor_id", ""))
	if actor_id != "":
		var actor := _actor_in(state, actor_id)
		if str(actor.get("side", "")) == "party":
			_submit_select_leader(actor_id)
			_refresh(false)
			return
		if str(actor.get("side", "")) == "enemy" and bool(actor.get("visible", false)):
			var leader := _explore_actor_id()
			var attack_name := ""
			var leader_actor := _actor_in(state, leader)
			var attacks: Array = leader_actor.get("attacks", [])
			if not attacks.is_empty():
				attack_name = str(attacks[0])
			_submit_attack(leader, actor_id, attack_name)
			_refresh(false)
			return
	var point: Vector3 = hit.get("point", Vector3.ZERO)
	var dest := _nav_destination(point)
	var leader_id := _explore_actor_id()
	var result: Dictionary = _submit_explore_move(leader_id, dest.x, dest.y)
	if not result.get("ok", false):
		status_label.text = str(result.get("error", "failed"))
		return
	_refresh(false)

func _handle_click() -> void:
	var hit := _raycast()
	if hit.is_empty():
		return
	var cell: Vector2i = hit.get("cell", Vector2i(-1, -1))
	var current := str(state.get("current", ""))
	var before := state.duplicate(true)
	var result := {"ok": true}
	if mode == "move":
		var actor := _current_actor()
		if int(actor.get("x", -1)) == cell.x and int(actor.get("y", -1)) == cell.y:
			return
		result = _submit_move(current, cell.x, cell.y)
	elif mode == "attack":
		var target_id := str(hit.get("actor_id", ""))
		if target_id == "":
			var actor := _actor_at(cell)
			target_id = str(actor.get("id", ""))
		if target_id == "":
			return
		last_click_target_id = target_id
		result = _submit_attack(current, target_id, selected_attack)
	elif mode == "cast":
		var target_id := str(hit.get("actor_id", ""))
		if target_id == "":
			target_id = str(_actor_at(cell).get("id", ""))
		last_click_target_id = target_id
		result = _submit_cast(current, selected_spell, target_id, cell.x, cell.y)
	if not result.get("ok", false):
		status_label.text = str(result.get("error", "failed"))
		return
	busy = true
	await _present_transition(before, _live_state())
	busy = false
	_refresh(false)
	_update_reaction_prompt()

func _raycast() -> Dictionary:
	var camera := get_viewport().get_camera_3d()
	if camera == null:
		return {}
	var mouse := get_viewport().get_mouse_position()
	var from := camera.project_ray_origin(mouse)
	var to := from + camera.project_ray_normal(mouse) * 200.0
	var query := PhysicsRayQueryParameters3D.create(from, to)
	query.collision_mask = 3
	var hit := get_world_3d().direct_space_state.intersect_ray(query)
	if hit.is_empty():
		return {}
	var collider = hit.get("collider")
	var actor_id := ""
	if collider and collider.has_meta("actor_id"):
		actor_id = str(collider.get_meta("actor_id"))
	var point: Vector3 = hit.get("position", Vector3.ZERO)
	var cell := Vector2i(int(floor(point.x / CELL)), int(floor(point.z / CELL)))
	if actor_id != "":
		var actor := _actor_in(state, actor_id)
		cell = Vector2i(int(actor.get("x", 0)), int(actor.get("y", 0)))
	return {"cell": cell, "actor_id": actor_id, "point": point}

func _update_overlays() -> void:
	for child in overlays.get_children():
		child.queue_free()
	if state.is_empty():
		return
	if mode == "move":
		for cell in reachable:
			_add_overlay(int(cell.get("x", 0)), int(cell.get("y", 0)), Color(0.25, 0.7, 0.42, 0.28))
		if _is_reachable(hover_cell):
			for step in _preview_path(hover_cell):
				_add_overlay(step.x, step.y, Color(1.0, 0.86, 0.2, 0.72))
	elif mode == "attack" or mode == "cast":
		for cell in _range_cells():
			_add_overlay(cell.x, cell.y, Color(0.7, 0.25, 0.2, 0.22))
		if selected_spell == "srd51.burning_hands" and hover_cell.x >= 0:
			var caster := _current_actor()
			for cell in _cone_cells(hover_cell):
				var occupant := _actor_at(cell)
				var friendly := not occupant.is_empty() and str(occupant.get("side", "")) == str(caster.get("side", ""))
				_add_overlay(cell.x, cell.y, Color(0.25, 0.55, 1.0, 0.55) if friendly else Color(1.0, 0.45, 0.1, 0.5))
		elif hover_cell.x >= 0:
			_add_overlay(hover_cell.x, hover_cell.y, Color(0.95, 0.8, 0.2, 0.5))

func _add_overlay(x: int, y: int, color: Color) -> void:
	var tile := MeshInstance3D.new()
	var mesh := BoxMesh.new()
	mesh.size = Vector3(CELL - 0.18, 0.04, CELL - 0.18)
	tile.mesh = mesh
	tile.position = _cell_world(x, y) + Vector3(0.0, 0.08, 0.0)
	var mat := _mat(color, 0.4)
	mat.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA
	tile.material_override = mat
	overlays.add_child(tile)

func _update_hover_label(hit: Dictionary) -> void:
	hover_label.visible = false
	if mode != "attack" and mode != "cast":
		return
	var actor_id := str(hit.get("actor_id", ""))
	if actor_id == "":
		actor_id = str(_actor_at(hover_cell).get("id", ""))
	var target := _actor_in(state, actor_id)
	var current := _current_actor()
	if target.is_empty() or current.is_empty() or str(target.get("side", "")) == str(current.get("side", "")):
		return
	var chance := _hit_chance(current, target)
	var cover: Dictionary = encounter.get_cover(str(current.get("id", "")), actor_id)
	var cover_name := str(cover.get("cover", "none"))
	var cover_text := ""
	if cover_name == "half":
		cover_text = "  half cover +2"
	elif cover_name == "three_quarters":
		cover_text = "  3/4 cover +5"
	elif cover_name == "total":
		cover_text = "  total cover"
	hover_label.text = "%s  %d%%%s" % [str(target.get("name", actor_id)), chance, cover_text]
	hover_label.position = _cell_world(int(target.get("x", 0)), int(target.get("y", 0))) + Vector3(0, 2.4, 0)
	hover_label.visible = true
	if cover_text != "":
		status_label.text = "%s%s" % [str(target.get("name", actor_id)), cover_text]

func _hit_chance(attacker: Dictionary, target: Dictionary) -> int:
	var bonus := 0
	if mode == "cast":
		bonus = int(attacker.get("spell_attack", 0))
		if selected_spell in ["srd51.sacred_flame", "srd51.burning_hands", "srd51.cure_wounds", "srd51.magic_missile"]:
			return 100 if selected_spell != "srd51.sacred_flame" and selected_spell != "srd51.burning_hands" else 50
	else:
		for info in attacker.get("attack_info", []):
			if str(info.get("name", "")) == selected_attack:
				bonus = int(info.get("bonus", 0))
	var ac := int(target.get("ac", 10))
	var hits := 0
	for face in range(1, 21):
		if face == 1:
			continue
		if face == 20 or face + bonus >= ac:
			hits += 1
	return int(round(100.0 * float(hits) / 20.0))

func _range_cells() -> Array:
	var current := _current_actor()
	if current.is_empty():
		return []
	var origin := Vector2i(int(current.get("x", 0)), int(current.get("y", 0)))
	var reach_ft := 5
	if mode == "attack":
		for info in current.get("attack_info", []):
			if str(info.get("name", "")) == selected_attack:
				reach_ft = int(info.get("range_long", 0))
				if reach_ft <= 0:
					reach_ft = int(info.get("range_normal", 0))
				if reach_ft <= 0:
					reach_ft = int(info.get("reach", 5))
	elif selected_spell == "srd51.fire_bolt" or selected_spell == "srd51.magic_missile":
		reach_ft = 120
	elif selected_spell == "srd51.sacred_flame":
		reach_ft = 60
	elif selected_spell == "srd51.cure_wounds":
		reach_ft = 5
	elif selected_spell == "srd51.burning_hands":
		reach_ft = 15
	var cells: Array = []
	var width := int(state.get("width", 0))
	var height := int(state.get("height", 0))
	for y in height:
		for x in width:
			var dist: int = max(abs(x - origin.x), abs(y - origin.y)) * 5
			if dist > 0 and dist <= reach_ft:
				cells.append(Vector2i(x, y))
	return cells

func _cone_cells(aim: Vector2i) -> Array:
	var current := _current_actor()
	var origin := Vector2i(int(current.get("x", 0)), int(current.get("y", 0)))
	var cells: Array = []
	var width := int(state.get("width", 0))
	var height := int(state.get("height", 0))
	var ax := float(aim.x - origin.x)
	var ay := float(aim.y - origin.y)
	var alen := sqrt(ax * ax + ay * ay)
	if alen <= 0.0:
		return cells
	for y in height:
		for x in width:
			var dist: int = max(abs(x - origin.x), abs(y - origin.y)) * 5
			if dist <= 0 or dist > 15:
				continue
			var vx := float(x - origin.x)
			var vy := float(y - origin.y)
			var vlen := sqrt(vx * vx + vy * vy)
			if vlen <= 0.0:
				continue
			var dot := (ax * vx + ay * vy) / (alen * vlen)
			if dot >= 0.8944271909999159:
				cells.append(Vector2i(x, y))
	return cells

func _preview_path(goal: Vector2i) -> Array:
	var current := _current_actor()
	if current.is_empty():
		return []
	var start := Vector2i(int(current.get("x", 0)), int(current.get("y", 0)))
	var blocked := _cell_set(state.get("blocked", []))
	var difficult := _cell_set(state.get("difficult", []))
	var occupied := {}
	for actor in state.get("actors", []):
		if str(actor.get("id", "")) == str(current.get("id", "")):
			continue
		if int(actor.get("hp", 0)) <= 0:
			continue
		occupied[Vector2i(int(actor.get("x", 0)), int(actor.get("y", 0)))] = str(actor.get("side", ""))
	var frontier: Array = [start]
	var came := {start: start}
	var cost := {start: 0}
	var movement := int(current.get("movement", 0))
	var prone := bool(current.get("prone", false))
	while not frontier.is_empty():
		var best_i := 0
		for i in frontier.size():
			if int(cost[frontier[i]]) < int(cost[frontier[best_i]]):
				best_i = i
		var cur: Vector2i = frontier[best_i]
		frontier.remove_at(best_i)
		if cur == goal:
			break
		for dy in range(-1, 2):
			for dx in range(-1, 2):
				if dx == 0 and dy == 0:
					continue
				var nxt := Vector2i(cur.x + dx, cur.y + dy)
				if nxt.x < 0 or nxt.y < 0 or nxt.x >= int(state.get("width", 0)) or nxt.y >= int(state.get("height", 0)):
					continue
				if blocked.has(nxt):
					continue
				if occupied.has(nxt) and occupied[nxt] != str(current.get("side", "")):
					continue
				if occupied.has(nxt) and nxt == goal:
					continue
				var step := 5
				if difficult.has(nxt):
					step += 5
				if prone:
					step += 5
				var next_cost := int(cost[cur]) + step
				if next_cost > movement:
					continue
				if cost.has(nxt) and int(cost[nxt]) <= next_cost:
					continue
				cost[nxt] = next_cost
				came[nxt] = cur
				frontier.append(nxt)
	if not came.has(goal):
		return []
	var path: Array = []
	var cursor := goal
	while cursor != start:
		path.append(cursor)
		cursor = came[cursor]
	path.reverse()
	return path

func _is_reachable(cell: Vector2i) -> bool:
	for entry in reachable:
		if int(entry.get("x", -1)) == cell.x and int(entry.get("y", -1)) == cell.y:
			return true
	return false

func _load_camera_fade() -> Dictionary:
	var path := ProjectSettings.globalize_path("res://ui/combat_camera.yaml")
	var values := {"fade_occluders": "true", "fade_alpha": "0.16"}
	if not FileAccess.file_exists(path):
		return values
	for line in FileAccess.get_file_as_string(path).split("\n"):
		var trimmed := line.strip_edges()
		if trimmed == "" or trimmed.begins_with("#") or not trimmed.contains(":"):
			continue
		values[trimmed.get_slice(":", 0).strip_edges()] = trimmed.substr(trimmed.find(":") + 1).strip_edges()
	return values

func _fade_occluders() -> void:
	if not bool(str(camera_fade.get("fade_occluders", "true")) == "true"):
		return
	var camera := _active_camera()
	if camera == null:
		return
	var fade_alpha := float(camera_fade.get("fade_alpha", 0.16))
	var targets: Array[Vector3] = []
	for actor in state.get("actors", []):
		if not bool(actor.get("visible", true)) and str(actor.get("side", "")) != "party":
			continue
		targets.append(_actor_world_pos(actor) + Vector3(0.0, 1.0, 0.0))
	for wall in occluders:
		if wall == null or not is_instance_valid(wall):
			continue
		var mesh := wall as MeshInstance3D
		if mesh == null or mesh.mesh == null:
			continue
		var mat := mesh.material_override as StandardMaterial3D
		if mat == null:
			continue
		var aabb: AABB = mesh.global_transform * mesh.get_aabb()
		var blocks := false
		for target in targets:
			if aabb.intersects_segment(camera.global_position, target) != null:
				blocks = true
				break
		if blocks:
			mat.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA
			mat.albedo_color.a = fade_alpha
		else:
			mat.transparency = BaseMaterial3D.TRANSPARENCY_DISABLED
			mat.albedo_color.a = 1.0

func _follow_active() -> void:
	var current := _current_actor()
	if current.is_empty():
		current = _actor_in(state, str(state.get("leader", "")))
	if current.is_empty() or camera_rig == null:
		return
	camera_rig.set_follow(_actor_world_pos(current))
	if camera_rig.global_position == Vector3.ZERO:
		camera_rig.snap_to_follow()

func _cell_world(x: int, y: int) -> Vector3:
	return Vector3((float(x) + 0.5) * CELL, 0.0, (float(y) + 0.5) * CELL)

func _feet_world(x_feet: float, y_feet: float) -> Vector3:
	return Vector3(x_feet / 5.0 * CELL, 0.0, y_feet / 5.0 * CELL)

func _actor_world_pos(actor: Dictionary) -> Vector3:
	if actor.has("world_x_feet"):
		return _feet_world(float(actor.get("world_x_feet", 0.0)), float(actor.get("world_y_feet", 0.0)))
	return _cell_world(int(actor.get("x", 0)), int(actor.get("y", 0)))

func _has_roamer() -> bool:
	if str(state.get("mode", "")) != "combat":
		return false
	for actor in state.get("actors", []):
		if not bool(actor.get("in_combat", true)) and int(actor.get("hp", 0)) > 0:
			return true
	return false

func _spawn_lights() -> void:
	if lights_root.get_child_count() > 0:
		return
	for light in state.get("lights", []):
		var node := OmniLight3D.new()
		node.light_color = Color(1.0, 0.72, 0.38)
		node.light_energy = 3.4 if str(light.get("kind", "")) == "brazier" else 2.4
		node.omni_range = (float(light.get("bright_feet", 20)) + float(light.get("dim_feet", 20))) / 5.0 * CELL
		node.shadow_enabled = true
		node.position = _feet_world(float(light.get("x_feet", 0.0)), float(light.get("y_feet", 0.0))) + Vector3(0, 1.6, 0)
		lights_root.add_child(node)
		var flame := MeshInstance3D.new()
		var mesh := SphereMesh.new()
		mesh.radius = 0.12
		mesh.height = 0.24
		flame.mesh = mesh
		flame.position = node.position
		flame.material_override = _mat(Color(1.0, 0.55, 0.15), 0.3)
		lights_root.add_child(flame)

func _build_navmesh(width: int, height: int, blocked: Dictionary) -> void:
	if nav_region != null:
		return
	nav_region = NavigationRegion3D.new()
	var navmesh := NavigationMesh.new()
	var vertices := PackedVector3Array()
	var polygons: Array = []
	for y in height:
		for x in width:
			if blocked.has(Vector2i(x, y)):
				continue
			var i := vertices.size()
			var origin := Vector3(float(x) * CELL, 0.0, float(y) * CELL)
			vertices.append(origin)
			vertices.append(origin + Vector3(CELL, 0, 0))
			vertices.append(origin + Vector3(CELL, 0, CELL))
			vertices.append(origin + Vector3(0, 0, CELL))
			polygons.append(PackedInt32Array([i, i + 1, i + 2, i + 3]))
	navmesh.vertices = vertices
	for polygon in polygons:
		navmesh.add_polygon(polygon)
	nav_region.navigation_mesh = navmesh
	add_child(nav_region)

func _nav_destination(point: Vector3) -> Vector2:
	var feet := Vector2(point.x / CELL * 5.0, point.z / CELL * 5.0)
	if nav_region == null:
		return feet
	var map := nav_region.get_navigation_map()
	var start := _actor_world_pos(_actor_in(state, str(state.get("leader", "fighter"))))
	var path := NavigationServer3D.map_get_path(map, start, Vector3(point.x, 0.0, point.z), true)
	if path.size() > 0:
		var last: Vector3 = path[path.size() - 1]
		return Vector2(last.x / CELL * 5.0, last.z / CELL * 5.0)
	return feet

func _update_fog() -> void:
	for child in fog_root.get_children():
		child.queue_free()
	var party_has_darkvision := false
	for actor in state.get("actors", []):
		if str(actor.get("side", "")) == "party" and int(actor.get("darkvision", 0)) > 0:
			party_has_darkvision = true
	for cell in state.get("fog", []):
		var fog_state := str(cell.get("state", "unseen"))
		if fog_state == "visible":
			continue
		var tile := MeshInstance3D.new()
		var mesh := BoxMesh.new()
		mesh.size = Vector3(CELL - 0.02, 0.05, CELL - 0.02)
		tile.mesh = mesh
		tile.position = _cell_world(int(cell.get("x", 0)), int(cell.get("y", 0))) + Vector3(0, 0.12, 0)
		var color := Color(0.01, 0.01, 0.015, 0.92) if fog_state == "unseen" else Color(0.04, 0.04, 0.06, 0.55)
		if party_has_darkvision and fog_state == "visible":
			color = Color(0.2, 0.2, 0.22, 0.1)
		var mat := _mat(color, 0.8)
		mat.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA
		tile.material_override = mat
		fog_root.add_child(tile)

func _update_zone_ring() -> void:
	for child in zone_root.get_children():
		child.queue_free()
	if not bool(state.get("combat_active", false)):
		return
	var radius := float(state.get("join_radius_feet", 30)) / 5.0 * CELL
	for anchor in state.get("zone_anchors", []):
		var ring := MeshInstance3D.new()
		var mesh := TorusMesh.new()
		mesh.inner_radius = radius - 0.08
		mesh.outer_radius = radius
		ring.mesh = mesh
		ring.position = _feet_world(float(anchor.get("x_feet", 0.0)), float(anchor.get("y_feet", 0.0))) + Vector3(0, 0.06, 0)
		var mat := _mat(Color(0.85, 0.25, 0.2, 0.35), 0.4)
		mat.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA
		ring.material_override = mat
		zone_root.add_child(ring)

func _cell_set(cells: Array) -> Dictionary:
	var out := {}
	for cell in cells:
		out[Vector2i(cell)] = true
	return out

func _current_actor() -> Dictionary:
	return _actor_in(state, str(state.get("current", "")))

func _actor_in(source: Dictionary, id: String) -> Dictionary:
	for actor in source.get("actors", []):
		if str(actor.get("id", "")) == id:
			return actor
	return {}

func _actor_at(cell: Vector2i) -> Dictionary:
	for actor in state.get("actors", []):
		if int(actor.get("x", -1)) == cell.x and int(actor.get("y", -1)) == cell.y:
			if int(actor.get("hp", 0)) > 0 or str(actor.get("side", "")) == "party":
				return actor
	return {}

func _hovered_or_nearest_enemy() -> Dictionary:
	if hover_cell.x >= 0:
		var hovered := _actor_at(hover_cell)
		if not hovered.is_empty():
			return hovered
	for actor in state.get("actors", []):
		if str(actor.get("side", "")) == "enemy" and int(actor.get("hp", 0)) > 0:
			return actor
	return {}

func _save_coop_shot(role: String) -> void:
	await get_tree().process_frame
	await get_tree().process_frame
	var image := get_viewport().get_texture().get_image()
	if image == null:
		return
	var path := "/tmp/hexcore-coop-%s.png" % role
	image.save_png(path)
	print("COOP_SHOT %s" % path)

func _mat(color: Color, roughness: float) -> StandardMaterial3D:
	var mat := StandardMaterial3D.new()
	mat.albedo_color = color
	mat.roughness = roughness
	return mat

func _parse_coop_args() -> void:
	var args := OS.get_cmdline_user_args()
	var i := 0
	while i < args.size():
		var arg := str(args[i])
		if arg == "--host" or arg == "--coop-host":
			coop = true
			coop_role = "host"
		elif arg == "--join" or arg == "--coop-join":
			coop = true
			coop_role = "client"
			if i + 1 < args.size() and not str(args[i + 1]).begins_with("--"):
				i += 1
				var spec := str(args[i])
				if spec.contains(":"):
					coop_address = spec.get_slice(":", 0)
					coop_port = int(spec.get_slice(":", 1))
				else:
					coop_address = spec
		elif arg == "--port" and i + 1 < args.size():
			i += 1
			coop_port = int(args[i])
		elif arg == "--coop-smoke" and i + 1 < args.size():
			i += 1
			coop = true
			coop_smoke = true
			coop_role = str(args[i])
		elif arg == "--coop-shot" and i + 1 < args.size():
			i += 1
			coop = true
			coop_role = str(args[i])
			coop_smoke = true
		elif arg.begins_with("--rejoin="):
			rejoin_token = arg.get_slice("=", 1)
		i += 1

func _start_coop() -> void:
	codec = HexcoreSession.new()
	transport = Node.new()
	transport.set_script(load("res://net/coop_transport.gd"))
	transport.name = "CoopTransport"
	add_child(transport)
	_build_lobby()
	DisplayServer.window_set_title("Hexcore Co-op %s" % coop_role.capitalize())
	if coop_role == "host":
		session = HexcoreSession.new()
		var started: Dictionary = session.start_host(_data_root(), seed_value, 6)
		if not started.get("ok", false):
			status_label.text = "Host failed: %s" % started.get("error", "unknown")
			return
		player_id = str(session.get_host_player_id())
		var err: int = transport.host_listen(coop_port, 5)
		if err != OK:
			status_label.text = "Listen failed on port %s" % coop_port
			return
		transport.client_message.connect(_on_client_bytes)
		transport.peer_left.connect(_on_peer_left)
		print("COOP_HOST_LISTENING")
		_refresh(false)
		if coop_smoke:
			smoke_started_ms = Time.get_ticks_msec()
			call_deferred("_coop_smoke_host")
		return
	player_id = ""
	transport.host_message.connect(_on_host_bytes)
	transport.connected_to_host.connect(_on_connected_to_host)
	transport.connection_failed.connect(_on_join_failed)
	var join_err: int = transport.join_host(coop_address, coop_port)
	if join_err != OK:
		status_label.text = "Join failed"
		return
	status_label.text = "Connecting to %s:%s" % [coop_address, coop_port]
	if coop_smoke:
		smoke_started_ms = Time.get_ticks_msec()
		call_deferred("_coop_smoke_client")

func _build_lobby() -> void:
	lobby_panel = PanelContainer.new()
	lobby_panel.set_anchors_preset(Control.PRESET_CENTER)
	lobby_panel.offset_left = -260
	lobby_panel.offset_right = 260
	lobby_panel.offset_top = -180
	lobby_panel.offset_bottom = 180
	hud.add_child(lobby_panel)
	var box := VBoxContainer.new()
	lobby_panel.add_child(box)
	lobby_label = Label.new()
	lobby_label.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	box.add_child(lobby_label)
	for actor_id in ["fighter", "wizard", "cleric"]:
		var captured: String = str(actor_id)
		var button := Button.new()
		button.text = "Claim %s" % actor_id.capitalize()
		button.pressed.connect(func(): _lobby_claim(captured))
		box.add_child(button)
	var build := Button.new()
	build.text = "Build claimed character"
	build.pressed.connect(_lobby_build)
	box.add_child(build)
	var ready := Button.new()
	ready.text = "Ready"
	ready.pressed.connect(_lobby_ready)
	box.add_child(ready)

func _rebuild_lobby() -> void:
	if lobby_panel == null:
		return
	var playing := false
	if coop_role == "host" and session != null:
		playing = session.is_playing()
	elif client_state.get("playing", false):
		playing = true
	lobby_panel.visible = coop and not playing
	if playing:
		return
	var lobby: Dictionary = {}
	if coop_role == "host" and session != null:
		lobby = session.get_lobby()
	else:
		lobby = client_state.get("lobby", {})
	var text := "Co-op lobby  (%s)\nClaim a character, then ready up.\n" % player_id
	for slot in lobby.get("slots", []):
		if str(slot.get("player_id", "")) == "":
			continue
		text += "Slot %s  %s  %s  claimed %s%s\n" % [
			slot.get("slot", 0),
			slot.get("display_name", ""),
			"ready" if slot.get("ready", false) else "waiting",
			str(slot.get("claimed", [])),
			"" if slot.get("connected", false) else "  (disconnected)",
		]
	lobby_label.text = text

func _lobby_claim(actor_id: String) -> void:
	if coop_role == "host":
		session.claim(player_id, actor_id)
		_broadcast_lobby()
		_refresh(false)
		return
	transport.send_to_host(codec.encode_claim(actor_id))

func _claimed_actor() -> String:
	var lobby: Dictionary = {}
	if coop_role == "host" and session != null:
		lobby = session.get_lobby()
	else:
		lobby = client_state.get("lobby", {})
	for slot in lobby.get("slots", []):
		if str(slot.get("player_id", "")) == player_id:
			var claimed: Array = slot.get("claimed", [])
			if claimed.size() > 0:
				return str(claimed[0])
	return ""

func _lobby_build() -> void:
	var actor_id := _claimed_actor()
	if actor_id == "":
		status_label.text = "Claim a character before building"
		return
	var packed: PackedScene = load("res://creation.tscn")
	var creator_view: Node = packed.instantiate()
	creator_view.coop_mode = true
	creator_view.coop_actor = actor_id
	creator_view.submitted.connect(func(draft_json: String):
		_submit_built_character(actor_id, draft_json)
		creator_view.queue_free()
	)
	add_child(creator_view)

func _submit_built_character(actor_id: String, draft_json: String) -> void:
	if coop_role == "host":
		var result: Dictionary = session.submit_character(player_id, actor_id, draft_json)
		if not result.get("ok", false):
			status_label.text = "Host rejected character: %s" % result.get("error", "")
		_broadcast_lobby()
		_refresh(false)
		return
	transport.send_to_host(codec.encode_submit_character(actor_id, draft_json))

func _lobby_ready() -> void:
	if coop_role == "host":
		session.set_ready(player_id, true)
		_broadcast_lobby()
		_refresh(false)
		return
	transport.send_to_host(codec.encode_ready(true))

func _on_connected_to_host() -> void:
	transport.send_to_host(codec.encode_hello("Client", rejoin_token))

func _on_join_failed() -> void:
	status_label.text = "Could not connect to host"

func _on_peer_left(peer_id: int) -> void:
	if not peer_players.has(peer_id):
		return
	var dropped := str(peer_players[peer_id])
	session.disconnect_player(dropped)
	peer_players.erase(peer_id)
	_broadcast_lobby()

func _on_client_bytes(peer_id: int, bytes: PackedByteArray) -> void:
	var message: Dictionary = codec.decode_message(bytes)
	if not message.get("ok", false):
		return
	var kind := str(message.get("type", ""))
	if kind == "hello" or kind == "rejoin":
		var joined: Dictionary = session.join_player(str(message.get("display_name", "Client")), str(message.get("rejoin_token", "")))
		if not joined.get("ok", false):
			return
		peer_players[peer_id] = str(joined.get("player_id", ""))
		transport.send_to_peer(peer_id, session.encode_welcome(str(joined.get("player_id", "")), int(joined.get("slot", 0)), str(joined.get("rejoin_token", "")), session.get_max_players()))
		transport.send_to_peer(peer_id, session.encode_snapshot(str(joined.get("player_id", ""))))
		_broadcast_lobby()
		return
	var player := str(peer_players.get(peer_id, ""))
	if player == "":
		return
	var handled: Dictionary = session.handle_client_bytes(player, bytes)
	if kind == "submit_character" and not handled.get("accepted", handled.get("ok", true)):
		status_label.text = "Host rejected character: %s" % handled.get("error", "")
	_broadcast_views()
	_refresh(false)

func _on_host_bytes(bytes: PackedByteArray) -> void:
	var message: Dictionary = codec.decode_message(bytes)
	if not message.get("ok", false):
		return
	var kind := str(message.get("type", ""))
	if kind == "welcome":
		player_id = str(message.get("player_id", player_id))
		rejoin_token = str(message.get("rejoin_token", ""))
		return
	if kind == "snapshot" or kind == "delta":
		_apply_client_state(message.get("state", {}), kind == "delta")
		_refresh(false)

func _apply_client_state(incoming: Dictionary, delta: bool) -> void:
	if not delta or client_state.is_empty():
		client_state = incoming.duplicate(true)
		return
	var merged := incoming.duplicate(true)
	var log: Array = client_state.get("log", []).duplicate()
	log.append_array(incoming.get("log", []))
	merged["log"] = log
	var dice: Array = client_state.get("dice", []).duplicate()
	dice.append_array(incoming.get("dice", []))
	merged["dice"] = dice
	client_state = merged

func _broadcast_lobby() -> void:
	_broadcast_views()

func _broadcast_views() -> void:
	if coop_role != "host" or session == null:
		return
	for peer_id in peer_players.keys():
		var pid := str(peer_players[peer_id])
		transport.send_to_peer(int(peer_id), session.encode_snapshot(pid))

func _coop_process(delta: float) -> void:
	if coop_role == "host" and session != null:
		if session.is_playing():
			session.tick(delta)
			_broadcast_views()
		_refresh(false)
	elif coop_role == "client" and not client_state.is_empty():
		_refresh(false)

func _live_state() -> Dictionary:
	if not coop:
		return encounter.get_state() if encounter != null else {}
	if coop_role == "host" and session != null:
		return session.get_view_state(player_id)
	return client_state

func _combat_log() -> Array:
	if not coop:
		return encounter.get_combat_log() if encounter != null else []
	return state.get("log", [])

func _dice_log() -> Array:
	if not coop:
		return encounter.get_dice_log() if encounter != null else []
	return state.get("dice", [])

func _owns_actor(actor_id: String) -> bool:
	var actor := _actor_in(state, actor_id)
	return str(actor.get("player_id", "")) == player_id

func _explore_actor_id() -> String:
	if not coop:
		return str(state.get("leader", "fighter"))
	for actor in state.get("actors", []):
		if str(actor.get("player_id", "")) == player_id:
			return str(actor.get("id", ""))
	return str(state.get("leader", "fighter"))

func _submit_explore_move(actor_id: String, x_feet: float, y_feet: float) -> Dictionary:
	if not coop:
		return encounter.submit_explore_move(actor_id, player_id, x_feet, y_feet)
	var intent := {
		"type": "explore_move",
		"actor_id": actor_id,
		"dest_x_feet": x_feet,
		"dest_y_feet": y_feet,
		"world_destination": true,
	}
	return _send_or_submit(intent)

func _submit_select_leader(actor_id: String) -> Dictionary:
	if not coop:
		return encounter.submit_select_leader(actor_id, player_id)
	return _send_or_submit({"type": "select_leader", "actor_id": actor_id})

func _submit_move(actor_id: String, x: int, y: int) -> Dictionary:
	if not coop:
		return encounter.submit_move(actor_id, x, y)
	return _send_or_submit({"type": "move", "actor_id": actor_id, "x": x, "y": y})

func _submit_attack(actor_id: String, target_id: String, attack_name: String) -> Dictionary:
	if not coop:
		return encounter.submit_attack(actor_id, target_id, attack_name)
	return _send_or_submit({"type": "attack", "actor_id": actor_id, "target_id": target_id, "action_id": attack_name})

func _submit_cast(actor_id: String, spell_id: String, target_id: String, x: int, y: int) -> Dictionary:
	if not coop:
		return encounter.submit_cast(actor_id, spell_id, target_id, x, y)
	return _send_or_submit({"type": "cast", "actor_id": actor_id, "action_id": spell_id, "target_id": target_id, "aim_x": x, "aim_y": y})

func _submit_simple(actor_id: String, action: String) -> Dictionary:
	if not coop:
		return encounter.submit_simple(actor_id, action)
	return _send_or_submit({"type": action, "actor_id": actor_id})

func _submit_reaction(actor_id: String, accept: bool) -> Dictionary:
	if not coop:
		return encounter.submit_reaction(actor_id, accept)
	return _send_or_submit({"type": "react" if accept else "decline_reaction", "actor_id": actor_id})

func _send_or_submit(intent: Dictionary) -> Dictionary:
	if coop_role == "host":
		var result: Dictionary = session.submit_intent(player_id, intent)
		_broadcast_views()
		return result
	transport.send_to_host(codec.encode_intent(intent))
	return {"ok": true}

func _coop_smoke_host() -> void:
	session.claim(player_id, "fighter")
	var waited := 0
	while waited < 80:
		var lobby: Dictionary = session.get_lobby()
		var client_claimed := false
		for slot in lobby.get("slots", []):
			if str(slot.get("player_id", "")) == "player-2" and slot.get("claimed", []).size() > 0:
				client_claimed = true
		if client_claimed:
			break
		await get_tree().create_timer(0.1).timeout
		waited += 1
	session.set_ready(player_id, true)
	waited = 0
	while not session.is_playing() and waited < 80:
		await get_tree().create_timer(0.1).timeout
		waited += 1
	if not session.is_playing():
		push_error("coop smoke host never left the lobby")
		get_tree().quit()
		return
	session.submit_intent(player_id, {
		"type": "explore_move",
		"actor_id": "fighter",
		"dest_x_feet": 32.5,
		"dest_y_feet": 12.5,
		"world_destination": true,
	})
	for _i in 12:
		session.tick(0.25)
		_broadcast_views()
		await get_tree().process_frame
	session.submit_intent(player_id, {
		"type": "explore_move",
		"actor_id": "fighter",
		"dest_x_feet": 102.5,
		"dest_y_feet": 32.5,
		"world_destination": true,
	})
	waited = 0
	while waited < 80:
		session.tick(0.35)
		_broadcast_views()
		var view: Dictionary = session.get_view_state(player_id)
		if str(view.get("mode", "")) == "combat" or bool(view.get("combat_active", false)):
			break
		await get_tree().process_frame
		waited += 1
	waited = 0
	var start_round := int(session.get_view_state(player_id).get("round", 0))
	while waited < 40:
		var view: Dictionary = session.get_view_state(player_id)
		if bool(view.get("pending_reaction", {}).get("active", false)):
			session.submit_intent(player_id, {"type": "decline_reaction", "actor_id": str(view.get("pending_reaction", {}).get("reactor", ""))})
		elif str(view.get("current_side", "")) == "party" and _owns_actor_in(view, str(view.get("current", ""))):
			session.submit_intent(player_id, {"type": "dodge", "actor_id": str(view.get("current", ""))})
			session.submit_intent(player_id, {"type": "end_turn", "actor_id": str(view.get("current", ""))})
		session.tick(0.2)
		_broadcast_views()
		if int(session.get_view_state(player_id).get("round", 0)) > start_round and start_round > 0:
			break
		await get_tree().process_frame
		waited += 1
	if session.is_playing():
		print("COOP_SMOKE_OK")
	if not headless:
		await _save_coop_shot("host")
	get_tree().quit()

func _owns_actor_in(view: Dictionary, actor_id: String) -> bool:
	for actor in view.get("actors", []):
		if str(actor.get("id", "")) == actor_id:
			return str(actor.get("player_id", "")) == player_id
	return false

func _coop_smoke_client() -> void:
	var waited := 0
	while player_id == "" and waited < 80:
		await get_tree().create_timer(0.1).timeout
		waited += 1
	if player_id == "":
		push_error("coop smoke client never received welcome")
		get_tree().quit()
		return
	transport.send_to_host(codec.encode_claim("wizard"))
	await get_tree().create_timer(0.2).timeout
	transport.send_to_host(codec.encode_ready(true))
	waited = 0
	while not bool(client_state.get("playing", false)) and waited < 80:
		await get_tree().create_timer(0.1).timeout
		waited += 1
	transport.send_to_host(codec.encode_intent({
		"type": "explore_move",
		"actor_id": "wizard",
		"dest_x_feet": 12.5,
		"dest_y_feet": 22.5,
		"world_destination": true,
	}))
	waited = 0
	while waited < 100:
		if str(client_state.get("mode", "")) == "combat" or int(client_state.get("round", 0)) >= 1:
			if str(client_state.get("current", "")) == "wizard":
				transport.send_to_host(codec.encode_intent({"type": "dodge", "actor_id": "wizard"}))
				transport.send_to_host(codec.encode_intent({"type": "end_turn", "actor_id": "wizard"}))
			if int(client_state.get("round", 0)) >= 2 or waited > 60:
				break
		await get_tree().create_timer(0.1).timeout
		waited += 1
	if bool(client_state.get("playing", false)):
		print("COOP_SMOKE_OK")
	if not headless:
		await _save_coop_shot("client")
	get_tree().quit()
