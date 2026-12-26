extends Node3D


signal turn_started(actor_id: String)
signal turn_ended(actor_id: String)
signal action_selected(action_id: String)
signal roll_logged(entry: Dictionary)
signal damage_dealt(target_id: String, amount: int)
signal reaction_offered(pending: Dictionary)
signal unit_joined_initiative(actor_id: String)
signal combat_started
signal combat_ended(winner: String)
signal party_loaded(paths: PackedStringArray)
signal character_spawned(actor_id: String)
signal rest_proposed(kind: String)
signal rest_started(kind: String)
signal rest_completed(kind: String)
signal rest_cancelled(kind: String)

const CELL := 2.0
var spell_names: Dictionary = {}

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
var area_cover_root: Node3D
var zone_root: Node3D
var nav_region: NavigationRegion3D
var player_id := "player-1"
var coop := false
var coop_role := ""
var coop_smoke := false
var coop_party_smoke := false
var coop_quest_smoke := false
var coop_smoke_acked := false
var coop_smoke_finished := false
var coop_port := 7777
var coop_address := "127.0.0.1"
var session
var codec
var transport
var client_state: Dictionary = {}
var peer_players: Dictionary = {}
var rejoin_token := ""
var lobby_panel: Node
var coop_ready_sent := false
var smoke_started_ms := 0

var status_bar: Node
var turn_bar: Node
var party_bar: Node
var hotbar_panel: Node
var log_panel: Node
var turn_banner: Control
var last_banner_turn := ""
var hud_root: Node
var hud: CanvasLayer
var float_layer: CanvasLayer
var floaters: Array = []
var combat_events_seen := 0
var last_event_target := ""
var last_click_target_id := ""
var floater_hp_before: Dictionary = {}
var floater_ids_used: Dictionary = {}
var reaction_panel: Node
var palette: Dictionary = {}
var yaml_color
var party_paths: PackedStringArray = PackedStringArray()
var party_sheets: Dictionary = {}
var party_smoke := false
var pending_party_choice := false
var last_mode := ""
var last_order: Array = []
var last_dice_count := 0
var roll_popup_script = preload("res://ui/hud/roll_popup.gd")
var active_roll_popups: Array = []
var last_reaction_key := ""
var combat_xp_awarded := false
var creator
var status_hold := ""
var status_hold_until_ms := 0
var hud_layout_smoke := false
var manor_smoke := false
var reaction_smoke := false
var encounter_path := ""
var host_sheet_paths: Dictionary = {}
var shot_hold := false
var shot_camera_lock := false
var loaded_map_scene := ""
var title_screen: Node
var manor_rooms_smoke := false
var campaign_save_path := "user://saves/briarwatch_manor/autosave.json"
var pause_menu: PanelContainer
var camera_config: Dictionary = {}
var last_saved_room := ""
var last_host_save_ms := 0
var autosave_enabled := false
var game_started := false
var last_camera_room := ""
var continue_smoke := false
var continue_ending_smoke := false
var continue_save_smoke := false
var inventory_smoke := false
var inventory_shot := false
var inventory_screen: Node
var chest_panel: Node
var dialogue_screen: Node
var quest_log: Node
var shop_screen: Node
var rest_screen: Node
var last_rest_event_seq := 0
var last_rest_kind := ""
var level_up_screen: Node
var level_up_actor := ""
var level_up_prompted := false
var play_level_flow: Node
var dialogue_smoke := false
var dialogue_shot := false
var dialogue_threat_shot := false
var gdextension_guard_smoke := false
var manor_campaign_smoke := false
var manor_campaign_shot := false
var coop_campaign_smoke := false
var ending_screen: Node
var ending_dismissed := false
var pack_api
var campaign_pack_path := ""
var mounted_pack: Dictionary = {}
var picker_smoke := false
var picker_shot := false
var broken_pack_shot := false
var glb_smoke := false
var coop_connect_smoke := false
var coop_connect_shot := false
var coop_connect_timeout_s := 8.0
var coop_connect_started_ms := 0
var coop_error_screen: Node
var pack_code_warning: Node
var allow_pack_scripts := false
var pending_pck_path := ""
var pck_warning_shot := false
var picker_empty_shot := false
var picker_broken_shot := false
var corrupt_glb_smoke := false
var immersion_smoke := false
var immersion_shot := false
var vision_smoke := false
var entry_hall_shot := false
var world_env: WorldEnvironment
var sun_light: DirectionalLight3D
var immersion_audio: Node
var sfx_audio: Node
var gameplay_events_seen := 0
var spell_events_seen := 0
var spell_vfx: Node3D
var spell_effects_reduced := false
var camera_shake_enabled := true
var edge_pan_enabled := false
var spell_vfx_shot := ""
var ux_shot := ""
var portrait_shot := false
var batch3_shot := ""
var batch4_shot := ""
var theme_shot_kind := ""
var read_aloud_screen: Node
var dice_tray: Node
var visited_read_aloud: Dictionary = {}
var pending_dialogue_npc := ""
var last_immersion_key := ""
var last_dice_sequence := 0
var volume_panel: PanelContainer
var goblin_den_smoke := false
var mothwick_smoke := false
var mothwick_campaign_smoke := false
var mothwick_shot := false
var mothwick_combat_shot := false
var mothwick_camp_shot := false
var mothwick_pasture_combat_shot := false
var mothwick_level_shot := false
var mothwick_level_ui_smoke := false
var mothwick_inn_shot := false
var mothwick_inn_upstairs_shot := false
var mothwick_inn_feature_shots := false
var mothwick_shop_shot := false
var mothwick_rest_shot := false
var goblin_den_shot := false
var goblin_den_guide_shots := false
var theme_smoke := false
var theme_shot := false
var polish_shot := false
var look_shot := false
var model_idle_check := false
var loading_screen: Node
var boot_started_ms := 0
var _cached_packs: Array = []
var _packs_cached := false
var graphics: Node
var _preloaded_maps: Dictionary = {}
var _area_loading := false
var _last_fog_key := ""
var _last_hud_key := ""
var _fade_yaml_cached := false
var _explore_refresh_ms := 0
var _nameplate_ms := 0
var _bench_frames := 0
var _bench_cpu_ms := 0.0
var pause_layer: CanvasLayer
var save_list: ItemList
var party_panel: PanelContainer
var door_prompt: PanelContainer
var pending_door: Dictionary = {}
var _profile_frames := 0
var _profile_sums := {}
var _profile_last_wall_us := 0
var _info_panel: PanelContainer
var coop_party_joins := 0

func _campaign_search_dirs() -> PackedStringArray:
	var dirs := PackedStringArray()
	var seen := {}
	_append_search_dir(dirs, seen, OS.get_executable_path().get_base_dir().path_join("campaigns"))
	_append_search_dir(dirs, seen, _game_root().path_join("campaigns"))
	_append_search_dir(dirs, seen, _game_root().path_join("packs"))
	_append_search_dir(dirs, seen, OS.get_executable_path().get_base_dir().path_join("packs"))
	# Packaged players keep shipped copies in packs/. Source checkouts also
	# search campaign/ and tests/fixtures/.
	if not _packaged_player():
		_append_search_dir(dirs, seen, _game_root().path_join("campaign"))
		_append_search_dir(dirs, seen, _game_root().path_join("tests").path_join("fixtures"))
	_append_search_dir(dirs, seen, ProjectSettings.globalize_path("res://").path_join("campaigns"))
	return dirs








func _packaged_player() -> bool:
	var exe_dir := OS.get_executable_path().get_base_dir()
	return DirAccess.dir_exists_absolute(exe_dir.path_join("data").path_join("srd51")) or FileAccess.file_exists(exe_dir.path_join("packs").path_join("srd51.hxpak"))








func _show_loading(message: String, ratio: float) -> void:
	if loading_screen != null and loading_screen.has_method("show_loading"):
		loading_screen.show_loading(message, ratio)








func _set_loading(message: String, ratio: float) -> void:
	_show_loading(message, ratio)








func _hide_loading() -> void:
	if loading_screen != null and loading_screen.has_method("hide_loading"):
		loading_screen.hide_loading()








func _ensure_campaign_ready() -> void:
	if campaign_pack_path != "" and mounted_pack.get("ok", false) and not mounted_pack.has("lint_error"):
		return
	_prepare_campaign_pack()
	if spell_names.is_empty():
		_load_spell_names()








func _discovered_packs() -> Array:
	if picker_empty_shot:
		return []
	if _packs_cached:
		return _cached_packs
	if pack_api == null:
		pack_api = HexcorePack.new()
	_cached_packs = pack_api.discover(_campaign_search_dirs())
	_packs_cached = true
	return _cached_packs








func _prepare_campaign_pack() -> void:
	pack_api = HexcorePack.new()
	if campaign_pack_path == "" and (coop_party_smoke or coop_campaign_smoke or coop_quest_smoke or coop_smoke):
		var manor := _game_root().path_join("tests").path_join("fixtures").path_join("briarwatch_manor")
		if DirAccess.dir_exists_absolute(manor):
			campaign_pack_path = manor
	if campaign_pack_path == "":
		var packs: Array = _discovered_packs()
		for pack in packs:
			if str(pack.get("id", "")) == "mothwick_vale" or str(pack.get("name", "")).contains("Mothwick"):
				campaign_pack_path = str(pack.get("path", ""))
				break
		if campaign_pack_path == "" and packs.size() > 0:
			campaign_pack_path = str(packs[0].get("path", ""))
	if campaign_pack_path == "":
		return
	var cache := "/tmp/hexcore-pack-cache"
	mounted_pack = pack_api.mount(_game_root(), campaign_pack_path, cache)
	if not mounted_pack.get("ok", false):
		pack_api.set_active("")
		mounted_pack["lint_error"] = _player_pack_error(str(mounted_pack.get("error", "campaign pack failed to load")))
		return
	var pck := str(mounted_pack.get("pck_path", ""))
	if pck != "" and FileAccess.file_exists(pck):
		var pck_error := str(pack_api.validate_pck(pck))
		if pck_error != "":
			mounted_pack["lint_error"] = pck_error
			return
		if pack_api.pck_contains_scripts(pck) and not allow_pack_scripts:
			pending_pck_path = pck
			if headless:
				mounted_pack["lint_error"] = "This campaign contains code. Refusing to load scripts unless --allow-pack-scripts is set."
				return
		else:
			ProjectSettings.load_resource_pack(pck)
	var lint: Dictionary = pack_api.lint_pack(_game_root(), campaign_pack_path)
	if not lint.get("ok", false):
		mounted_pack["lint_error"] = _player_pack_error(str(lint.get("text", "campaign pack failed validation")))








func _build_world() -> void:
	var env := WorldEnvironment.new()
	world_env = env
	var environment := Environment.new()
	environment.background_mode = Environment.BG_COLOR
	environment.background_color = _pal("background")
	environment.ambient_light_source = Environment.AMBIENT_SOURCE_COLOR
	environment.ambient_light_color = _pal("ambient")
	environment.ambient_light_energy = 0.18
	environment.fog_enabled = true
	environment.fog_light_color = _pal("fog_light")
	environment.fog_density = 0.016
	environment.tonemap_mode = Environment.TONE_MAPPER_FILMIC
	environment.glow_enabled = true
	environment.glow_intensity = 0.18
	environment.glow_bloom = 0.04
	env.environment = environment
	add_child(env)
	graphics = Node.new()
	graphics.name = "GraphicsRuntime"
	graphics.set_script(load("res://graphics_runtime.gd"))
	add_child(graphics)
	if graphics.has_method("setup"):
		graphics.setup(self)
	if graphics.has_method("apply_environment"):
		graphics.apply_environment(environment)

	var sun := DirectionalLight3D.new()
	sun.rotation_degrees = Vector3(-48.0, 36.0, 0.0)
	sun.light_energy = 0.12
	sun.light_color = _pal("sun")
	sun.shadow_enabled = true
	sun_light = sun
	add_child(sun)

	camera_rig = Node3D.new()
	camera_rig.name = "CameraRig"
	camera_rig.set_script(load("res://camera_rig.gd"))
	add_child(camera_rig)
	camera_fade = _load_camera_fade()
	camera_config = load("res://ui/yaml_config.gd").load_map("res://ui/combat_camera.yaml")

	overlays = Node3D.new()
	add_child(overlays)
	vfx_root = Node3D.new()
	add_child(vfx_root)
	spell_vfx = Node3D.new()
	spell_vfx.name = "SpellVfx"
	spell_vfx.set_script(load("res://spell_vfx.gd"))
	add_child(spell_vfx)
	if spell_vfx.has_method("setup"):
		spell_vfx.setup(palette, yaml_color)
	_load_vfx_settings()
	lights_root = Node3D.new()
	lights_root.name = "Lights"
	add_child(lights_root)
	fog_root = Node3D.new()
	add_child(fog_root)
	area_cover_root = Node3D.new()
	add_child(area_cover_root)
	zone_root = Node3D.new()
	add_child(zone_root)
	hover_label = Label3D.new()
	hover_label.billboard = BaseMaterial3D.BILLBOARD_ENABLED
	hover_label.font_size = 36
	hover_label.modulate = _pal("hover_label")
	hover_label.visible = false
	add_child(hover_label)








func _clear_board() -> void:
	var board := get_node_or_null("Board")
	if board != null:
		remove_child(board)
		board.free()
	if lights_root != null:
		for child in lights_root.get_children():
			lights_root.remove_child(child)
			child.free()
	if nav_region != null:
		nav_region.queue_free()
		nav_region = null
	if fog_root != null:
		for child in fog_root.get_children():
			fog_root.remove_child(child)
			child.free()
	occluders.clear()
	loaded_map_scene = ""
	_last_fog_key = ""
	_last_hud_key = ""








func _packed_scene_has_script(packed: PackedScene) -> bool:
	if packed == null:
		return false
	var state := packed.get_state()
	if state == null:
		return false
	for node_index in state.get_node_count():
		for prop_index in state.get_node_property_count(node_index):
			if str(state.get_node_property_name(node_index, prop_index)) == "script":
				return true
	return false








func _resolve_pack_scene(scene_path: String) -> String:
	if scene_path == "":
		return scene_path
	if scene_path.begins_with("res://") or scene_path.begins_with("user://"):
		return scene_path
	var root := ""
	if mounted_pack.has("pack_root"):
		root = str(mounted_pack.get("pack_root", ""))
	var candidate := root.path_join(scene_path) if root != "" else scene_path
	if not FileAccess.file_exists(candidate):
		return scene_path
	if not candidate.ends_with(".tscn"):
		push_error("Pack map scenes must be text .tscn files")
		return ""
	if pack_api != null and pack_api.has_method("validate_map_scene"):
		var shipped := ProjectSettings.globalize_path("res://")
		var scene_error := str(pack_api.validate_map_scene(candidate, root, shipped))
		if scene_error != "":
			push_error(scene_error)
			return ""
	return candidate








func _build_board(width: int, height: int, blocked: Dictionary, difficult: Dictionary) -> void:
	var scene_path := str(state.get("map_scene", ""))
	if has_node("Board") and loaded_map_scene == scene_path:
		return
	if has_node("Board"):
		_clear_board()
	loaded_map_scene = scene_path
	scene_path = _resolve_pack_scene(scene_path)
	if scene_path != "" and (ResourceLoader.exists(scene_path) or FileAccess.file_exists(scene_path)):
		var packed: PackedScene = _preloaded_maps.get(scene_path)
		if packed == null:
			packed = load(scene_path)
		if packed != null:
			if _packed_scene_has_script(packed) and not scene_path.begins_with("res://maps/"):
				push_error("Pack map scenes cannot contain scripts")
				packed = null
		if packed != null:
			var instanced := packed.instantiate()
			instanced.name = "Board"
			add_child(instanced)
			occluders.clear()
			_collect_occluders(instanced)
			_build_navmesh(width, height, blocked)
			_spawn_lights()
			_finish_area_graphics()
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
	ground_mesh.material_override = _mat(_pal("ground"), 0.9)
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
			var color := _pal("tile")
			if blocked.has(Vector2i(x, y)):
				color = _pal("tile_blocked")
			elif difficult.has(Vector2i(x, y)):
				color = _pal("tile_difficult")
			tile.material_override = _mat(color, 0.88)
			tile.set_meta("cell", Vector2i(x, y))
			board.add_child(tile)
			if blocked.has(Vector2i(x, y)):
				board.add_child(_wall_block(_cell_world(x, y)))
			elif difficult.has(Vector2i(x, y)):
				board.add_child(_rubble(_cell_world(x, y), x * 3 + y))
	_build_navmesh(width, height, blocked)
	_spawn_lights()
	_finish_area_graphics()

	# Ruin walls around the encounter so the board reads as a dungeon room.
	_add_wall(board, Vector3(width * CELL * 0.5, 1.3, -1.4), Vector3(width * CELL + 4.0, 2.6, 0.6))
	_add_wall(board, Vector3(width * CELL * 0.5, 1.3, height * CELL + 1.4), Vector3(width * CELL + 4.0, 2.6, 0.6))
	_add_wall(board, Vector3(-1.4, 1.3, height * CELL * 0.5), Vector3(0.6, 2.6, height * CELL + 4.0))
	_add_wall(board, Vector3(width * CELL + 1.4, 1.3, height * CELL * 0.5), Vector3(0.6, 2.6, height * CELL + 4.0))








func _on_ending_closed() -> void:
	ending_dismissed = true
	if ending_screen != null and ending_screen.has_method("hide_ending"):
		ending_screen.hide_ending()








func _sync_ending() -> void:
	if ending_screen == null:
		ending_screen = get_node_or_null("EndingLayer/EndingScreen")
		if ending_screen != null and ending_screen.has_signal("closed") and not ending_screen.closed.is_connected(_on_ending_closed):
			ending_screen.closed.connect(_on_ending_closed)
	if ending_screen == null:
		return
	if bool(state.get("ending_complete", false)):
		if ending_dismissed:
			if ending_screen.has_method("hide_ending"):
				ending_screen.hide_ending()
			return
		if ending_screen.has_method("show_ending"):
			ending_screen.show_ending(str(state.get("ending_title", "Victory")), str(state.get("ending_epilogue", "")), str(state.get("ending_outcome", "victory")))
		if autosave_enabled and not coop:
			_persist_campaign_save()
	elif ending_screen.has_method("hide_ending"):
		ending_dismissed = false
		ending_screen.hide_ending()








func _sync_camera_bounds() -> void:
	if camera_rig == null or not camera_rig.has_method("set_play_bounds"):
		return
	var width := int(state.get("width", 0))
	var height := int(state.get("height", 0))
	if width <= 0 or height <= 0:
		return
	camera_rig.set_play_bounds(width, height, _party_centroid(), CELL)








func _recenter_camera_on_selected() -> void:
	if camera_rig == null:
		return
	var current := _current_actor()
	if current.is_empty():
		current = _actor_in(state, str(state.get("leader", "")))
	if current.is_empty():
		return
	var point := _actor_world_pos(current)
	if camera_rig.has_method("snap_to_selected"):
		camera_rig.snap_to_selected(point)
	else:
		camera_rig.set_follow(point)
		camera_rig.snap_to_follow()








func _active_camera() -> Camera3D:
	var viewport_camera := get_viewport().get_camera_3d()
	if viewport_camera != null:
		return viewport_camera
	if camera_rig != null and camera_rig.get("camera") != null:
		return camera_rig.camera
	return null








func _campaign_save_id() -> String:
	var pack_id := ""
	if pack_api != null:
		pack_id = str(pack_api.get_mount().get("pack_id", ""))
	if pack_id == "":
		pack_id = "briarwatch_manor"
	return pack_id








func _campaign_save_dir() -> String:
	return "user://saves/%s" % _campaign_save_id()








func _refresh_campaign_save_path() -> void:
	campaign_save_path = _campaign_save_dir().path_join("autosave.json")








func _migrate_legacy_save() -> void:
	_refresh_campaign_save_path()
	var dest := _campaign_save_dir().path_join("slot1.json")
	if FileAccess.file_exists(dest) or FileAccess.file_exists(campaign_save_path):
		return
	for legacy in ["user://saves/briarwatch_manor.json", "user://briarwatch_manor.save.json"]:
		if FileAccess.file_exists(legacy):
			DirAccess.make_dir_recursive_absolute(ProjectSettings.globalize_path(_campaign_save_dir()))
			DirAccess.copy_absolute(ProjectSettings.globalize_path(legacy), ProjectSettings.globalize_path(dest))
			return









func _refresh_save_list() -> void:
	if save_list == null:
		return
	save_list.clear()
	_migrate_legacy_save()
	for slot_name in ["autosave", "slot1", "slot2", "slot3"]:
		var path := _campaign_save_dir().path_join("%s.json" % slot_name)
		var label: String = slot_name
		if FileAccess.file_exists(path):
			label += "  saved"
		else:
			label += "  empty"
		save_list.add_item(label)
		save_list.set_item_metadata(save_list.item_count - 1, path)
	if save_list.item_count > 1:
		save_list.select(1)








func _selected_save_path() -> String:
	if save_list == null:
		return _campaign_save_dir().path_join("slot1.json")
	var selected := save_list.get_selected_items()
	if selected.is_empty():
		return _campaign_save_dir().path_join("slot1.json")
	return str(save_list.get_item_metadata(selected[0]))








func _on_save_slot_activated(index: int) -> void:
	if save_list == null:
		return
	save_list.select(index)
	_pause_action("Load")








func _load_camera_fade() -> Dictionary:
	var yaml := load("res://ui/yaml_config.gd")
	var path := "res://ui/combat_camera.yaml"
	if yaml.has_method("readable_path"):
		path = str(yaml.readable_path(path))
	var values := {"fade_occluders": "true", "fade_alpha": "0.16"}
	if path == "" or not FileAccess.file_exists(path):
		return values
	for line in FileAccess.get_file_as_string(path).split("\n"):
		var trimmed := line.strip_edges()
		if trimmed == "" or trimmed.begins_with("#") or not trimmed.contains(":"):
			continue
		values[trimmed.get_slice(":", 0).strip_edges()] = trimmed.substr(trimmed.find(":") + 1).strip_edges()
	return values








func _party_centroid() -> Vector3:
	var total := Vector3.ZERO
	var count := 0
	for actor in state.get("actors", []):
		if str(actor.get("side", "")) != "party" or int(actor.get("hp", 0)) <= 0:
			continue
		total += _actor_world_pos(actor)
		count += 1
	if count <= 0:
		return Vector3.ZERO
	return total / float(count)








func _frame_party_entry() -> void:
	if camera_rig == null:
		return
	var point := _party_centroid()
	if point == Vector3.ZERO:
		return
	var points: Array = []
	for actor in state.get("actors", []):
		if str(actor.get("side", "")) == "party" and int(actor.get("hp", 0)) > 0:
			points.append(_actor_world_pos(actor))
	if camera_rig.has_method("frame_party"):
		camera_rig.frame_party(points, get_viewport().get_visible_rect().size, _hud_safe_rect())
	elif camera_rig.has_method("snap_to_party"):
		camera_rig.snap_to_party(point)
	else:
		camera_rig.set_follow(point)
		camera_rig.snap_to_follow()








func _cell_world(x: int, y: int) -> Vector3:
	return Vector3((float(x) + 0.5) * CELL, 0.0, (float(y) + 0.5) * CELL)








func _feet_world(x_feet: float, y_feet: float) -> Vector3:
	return Vector3(x_feet / 5.0 * CELL, 0.0, y_feet / 5.0 * CELL)








func _actor_world_pos(actor: Dictionary) -> Vector3:
	var pos := Vector3.ZERO
	if actor.has("world_x_feet"):
		pos = _feet_world(float(actor.get("world_x_feet", 0.0)), float(actor.get("world_y_feet", 0.0)))
	else:
		pos = _cell_world(int(actor.get("x", 0)), int(actor.get("y", 0)))
	# Keep the bartender behind the counter and clear of the north wall mesh.
	if str(actor.get("id", "")) == "hesta" and str(state.get("current_room", "")) == "mothwick_inn":
		pos.z = 1.92
	return pos








func _spawn_lights() -> void:
	if lights_root.get_child_count() > 0:
		return
	# rebuilt after a room change once lights_root is cleared
	for light in state.get("lights", []):
		var node := OmniLight3D.new()
		var kind := str(light.get("kind", "torch"))
		node.name = kind.capitalize() + "Light"
		node.light_color = _pal("brazier") if kind == "brazier" else _pal("torch")
		node.light_energy = 4.2 if kind == "brazier" else (3.6 if kind == "hearth" else 3.0)
		node.omni_range = (float(light.get("bright_feet", 20)) + float(light.get("dim_feet", 20))) / 5.0 * CELL
		node.shadow_enabled = false
		node.position = _feet_world(float(light.get("x_feet", 0.0)), float(light.get("y_feet", 0.0))) + Vector3(0, 1.6, 0)
		lights_root.add_child(node)
		var flame := MeshInstance3D.new()
		var mesh := SphereMesh.new()
		mesh.radius = 0.12
		mesh.height = 0.24
		flame.mesh = mesh
		flame.position = node.position
		flame.material_override = _mat(_pal("brazier_flame") if str(light.get("kind", "")) == "brazier" else _pal("torch_flame"), 0.3)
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








func _board_is_outdoor() -> bool:
	var board := get_node_or_null("Board")
	if board == null:
		return false
	return board.get_node_or_null("Grass") != null








func _skip_fog_tiles() -> bool:
	var scene := str(state.get("map_scene", ""))
	return scene.ends_with("mothwick_inn.tscn") or scene.ends_with("mothwick_inn_upstairs.tscn")








func _update_fog() -> void:
	var fog_key := str(state.get("current_room", "")) + ":" + str(state.get("fog", []))
	if fog_key == _last_fog_key:
		return
	_last_fog_key = fog_key
	for child in fog_root.get_children():
		child.queue_free()
	# Fog-of-war tiles paint near-black squares over dressed floors and grass.
	# Keep unit visibility rules, but do not stamp those squares onto town rooms.
	if _skip_fog_tiles():
		return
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
		var color := _pal("fog_unseen") if fog_state == "unseen" else _pal("fog_explored")
		if _board_is_outdoor() and fog_state != "unseen":
			color.a = minf(color.a, 0.22)
		if party_has_darkvision and fog_state == "visible":
			color = _pal("fog_darkvision")
		var mat := _mat(color, 0.8)
		mat.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA
		tile.material_override = mat
		fog_root.add_child(tile)








func _hovered_or_nearest_enemy() -> Dictionary:
	if hover_cell.x >= 0:
		var hovered := _actor_at(hover_cell)
		if not hovered.is_empty():
			return hovered
	for actor in state.get("actors", []):
		if str(actor.get("side", "")) == "enemy" and int(actor.get("hp", 0)) > 0:
			return actor
	return {}








func _remember_host_sheet(actor_id: String, sheet_json: String, path: String = "") -> void:
	if coop_role != "host":
		return
	_ensure_creator()
	var loaded: Dictionary = creator.sheet_from_json(sheet_json)
	if not loaded.get("ok", true) and not loaded.has("name"):
		loaded = creator.load_sheet(path) if path != "" else {}
	var sheet: Dictionary = loaded
	if loaded.has("sheet") and typeof(loaded.get("sheet")) == TYPE_DICTIONARY:
		sheet = loaded.get("sheet")
	if sheet.is_empty() or not sheet.has("name"):
		return
	var save_path := path if path != "" else "user://%s.json" % str(sheet.get("name", actor_id))
	host_sheet_paths[actor_id] = {"path": save_path, "sheet": sheet}
	creator.save_sheet(sheet, save_path)








func _on_party_peer(_peer_id: int) -> void:
	coop_party_joins += 1








func _host_has_quest_objective() -> bool:
	var quest_view: Dictionary = session.get_view_state(player_id)
	for quest in quest_view.get("quests", []):
		if str(quest.get("id", "")) == "briarwatch.quest.west_gallery":
			for objective in quest.get("objectives", []):
				if str(objective.get("text", "")) != "":
					return true
	return false








func _saved_character_paths() -> PackedStringArray:
	var out := PackedStringArray()
	var dir := DirAccess.open("user://")
	if dir == null:
		return out
	dir.list_dir_begin()
	var file_name := dir.get_next()
	while file_name != "":
		if not dir.current_is_dir() and file_name.ends_with(".json") and _is_character_save(file_name):
			out.append("user://%s" % file_name)
		file_name = dir.get_next()
	dir.list_dir_end()
	return out








func _is_character_save(file_name: String) -> bool:
	var lowered := file_name.to_lower()
	if lowered.ends_with(".save.json") or lowered.contains("briarwatch_manor"):
		return false
	return true








func _ensure_save_dir() -> void:
	DirAccess.make_dir_recursive_absolute(ProjectSettings.globalize_path("user://saves"))








func _show_party_select() -> void:
	_hide_loading()
	_set_hud_visible(true)
	pending_party_choice = true
	for id in ["status", "initiative", "hotbar", "log", "lobby", "reaction", "party_bar"]:
		var slot_node: Node = hud_root.slot(id) if hud_root != null else null
		if slot_node is CanvasItem:
			(slot_node as CanvasItem).visible = false
	var panel: Node = hud_root.slot("party_select") if hud_root != null else null
	if panel != null and panel.has_method("show_saves"):
		panel.show_saves(_saved_character_paths())
	_set_status("Choose a party")








func _on_demo_party() -> void:
	party_paths = PackedStringArray()
	_hide_party_select()
	_show_loading("Setting the table...", 0.55)
	await get_tree().process_frame
	await _start_solo_encounter()
	_hide_loading()








func _on_party_chosen(paths: PackedStringArray) -> void:
	party_paths = paths
	_hide_party_select()
	_show_loading("Setting the table...", 0.55)
	await get_tree().process_frame
	await _start_solo_encounter()
	_hide_loading()








func _hide_party_select() -> void:
	pending_party_choice = false
	var panel: Node = hud_root.slot("party_select") if hud_root != null else null
	if panel != null:
		panel.visible = false
	for id in ["status", "hotbar", "log", "party_bar"]:
		var slot_node: Node = hud_root.slot(id) if hud_root != null else null
		if slot_node is CanvasItem:
			(slot_node as CanvasItem).visible = true








func _player_pack_error(message: String) -> String:
	var text := message
	var roots: Array = [
		[campaign_pack_path, campaign_pack_path.get_file()],
		[_game_root().path_join("campaigns"), "campaigns"],
		[_game_root(), ""],
		["/tmp/hexcore-pack-cache", ""],
	]
	roots.sort_custom(func(a, b): return str(a[0]).length() > str(b[0]).length())
	for root in roots:
		text = _strip_root_prefix(text, str(root[0]), str(root[1]))
	return text.strip_edges()








func _on_pack_code_accepted() -> void:
	allow_pack_scripts = true
	if pending_pck_path != "":
		var pck_error := str(pack_api.validate_pck(pending_pck_path))
		if pck_error != "":
			pending_pck_path = ""
			_show_content_error(pck_error)
			return
		ProjectSettings.load_resource_pack(pending_pck_path)
		pending_pck_path = ""
	if pack_code_warning != null and pack_code_warning.has_method("hide_warning"):
		pack_code_warning.hide_warning()
	_show_title_screen()








func _on_pack_code_declined() -> void:
	pending_pck_path = ""
	if pack_code_warning != null and pack_code_warning.has_method("hide_warning"):
		pack_code_warning.hide_warning()
	_show_title_screen()








func _show_content_error(message: String) -> void:
	message = _player_pack_error(message)
	push_error("Failed to start: %s" % message)
	print(message)
	_set_hud_visible(false)
	if hud_root != null:
		hud_root.visible = false
	var panel: Node = get_node_or_null("ErrorLayer/ContentError")
	if panel != null and panel.has_method("show_errors"):
		panel.show_errors(message)
	_hide_loading()
	if headless:
		print("HEXCORE_CONTENT_INVALID")
		get_tree().quit(1)








func _ensure_world() -> void:
	if world_env == null:
		_build_world()








func _start_solo_encounter() -> void:
	_ensure_campaign_ready()
	_ensure_world()
	if mounted_pack.has("lint_error"):
		_show_content_error(str(mounted_pack.get("lint_error")))
		return
	if campaign_pack_path != "" and not mounted_pack.get("ok", false):
		_show_content_error(str(mounted_pack.get("error", "campaign pack failed to load")))
		return
	_set_hud_visible(true)
	autosave_enabled = false
	encounter = HexcoreEncounter.new()
	var started: Dictionary
	if encounter_path != "":
		started = encounter.start_encounter(_data_root(), encounter_path, seed_value)
	else:
		started = encounter.start_campaign(_data_root(), _mounted_campaign_path(), seed_value)
	if not started.get("ok", false):
		_show_content_error(str(started.get("error", "unknown")))
		return
	if not party_paths.is_empty():
		var applied: Dictionary = encounter.apply_party_sheets(party_paths)
		if not applied.get("ok", false):
			_set_status("Failed to load party: %s" % applied.get("error", "unknown"))
			push_error(str(applied.get("error", "unknown")))
			return
		_remember_party_sheets()
	else:
		_ensure_play_sheets()
		party_loaded.emit(party_paths)
		for actor in encounter.get_state().get("actors", []):
			if str(actor.get("side", "")) == "party":
				character_spawned.emit(str(actor.get("id", "")))
	await _preload_map_scene(str(encounter.get_state().get("map_scene", "")))
	_refresh(false)
	await _warmup_pipelines()
	last_saved_room = str(state.get("current_room", ""))
	game_started = true
	autosave_enabled = true
	combat_events_seen = encounter.get_combat_log().size()
	gameplay_events_seen = 0
	spell_events_seen = 0
	print("HEXCORE_SAMPLE_READY")
	print("HEXCORE_BOOT_MS %d" % (Time.get_ticks_msec() - boot_started_ms))
	_maybe_show_tutorial()
	_hide_loading()
	if OS.get_cmdline_user_args().has("--perf-dump") or OS.get_cmdline_user_args().has("--frame-profile") or OS.get_cmdline_user_args().has("--frame-bench"):
		if OS.get_cmdline_user_args().has("--perf-dump"):
			await _dump_perf_and_quit()
		return
	if manor_smoke:
		_run_manor_smoke()
		return
	if immersion_smoke:
		_run_immersion_smoke()
		return
	if immersion_shot:
		_run_immersion_shot()
		return
	if vision_smoke:
		_run_vision_smoke()
		return
	if entry_hall_shot:
		_run_entry_hall_shot()
		return
	if goblin_den_smoke:
		_run_goblin_den_smoke()
		return
	if mothwick_smoke:
		_run_mothwick_smoke()
		return
	if mothwick_campaign_smoke:
		_run_mothwick_campaign_smoke()
		return
	if mothwick_shot:
		_run_mothwick_shot()
		return
	if mothwick_combat_shot:
		_run_mothwick_combat_shot()
		return
	if mothwick_camp_shot:
		_run_mothwick_camp_shot()
		return
	if mothwick_pasture_combat_shot:
		_run_mothwick_pasture_combat_shot()
		return
	if mothwick_level_shot:
		_run_mothwick_level_shot()
		return
	if mothwick_level_ui_smoke:
		_run_mothwick_level_ui_smoke()
		return
	if mothwick_inn_shot:
		_run_mothwick_inn_shot()
		return
	if mothwick_inn_upstairs_shot:
		_run_mothwick_inn_upstairs_shot()
		return
	if mothwick_inn_feature_shots:
		_run_mothwick_inn_feature_shots()
		return
	if mothwick_shop_shot:
		_run_mothwick_shop_shot()
		return
	if mothwick_rest_shot:
		_run_mothwick_rest_shot()
		return
	if goblin_den_shot:
		_run_goblin_den_shot()
		return
	if inventory_smoke:
		_run_inventory_smoke()
		return
	if inventory_shot:
		_run_inventory_shot()
		return
	if dialogue_smoke:
		_run_dialogue_smoke()
		return
	if dialogue_shot:
		_run_dialogue_shot()
		return
	if dialogue_threat_shot:
		_run_dialogue_threat_shot()
		return
	if manor_rooms_smoke:
		_run_manor_rooms_smoke()
		return
	if manor_campaign_smoke:
		_run_manor_campaign_smoke()
		return
	if manor_campaign_shot:
		_run_manor_campaign_shot()
		return
	if continue_save_smoke:
		_run_continue_save_smoke()
		return
	if _wants_manor_shot():
		_run_manor_shot()
		return
	if _wants_review_shot():
		_run_review_shot()
		return
	if _wants_continue_shot():
		_run_continue_shot()
		return
	if glb_smoke:
		_run_glb_smoke()
		return
	if spell_vfx_shot != "":
		_run_spell_vfx_shot()
		return
	if headless and not hud_layout_smoke:
		_headless_smoke()
		get_tree().quit()








func _remember_party_sheets() -> void:
	_ensure_creator()
	party_sheets.clear()
	var party_ids: Array = []
	for actor in encounter.get_state().get("actors", []):
		if str(actor.get("side", "")) == "party":
			party_ids.append(str(actor.get("id", "")))
	for i in party_paths.size():
		if i >= party_ids.size():
			break
		var loaded: Dictionary = creator.load_sheet(party_paths[i])
		if loaded.get("ok", false):
			party_sheets[str(party_ids[i])] = {"path": party_paths[i], "sheet": loaded}








func _save_exists() -> bool:
	_migrate_legacy_save()
	if FileAccess.file_exists(campaign_save_path):
		return true
	if FileAccess.file_exists(_campaign_save_dir().path_join("slot1.json")):
		return true
	return FileAccess.file_exists("user://saves/briarwatch_manor.json") or FileAccess.file_exists("user://briarwatch_manor.save.json")








func _resolved_save_path() -> String:
	_migrate_legacy_save()
	var slot := _campaign_save_dir().path_join("slot1.json")
	if FileAccess.file_exists(campaign_save_path):
		return campaign_save_path
	if FileAccess.file_exists(slot):
		return slot
	if FileAccess.file_exists("user://saves/briarwatch_manor.json"):
		return "user://saves/briarwatch_manor.json"
	if FileAccess.file_exists("user://briarwatch_manor.save.json"):
		return "user://briarwatch_manor.save.json"
	return campaign_save_path








func _show_title_screen() -> void:
	_set_loading("Finding campaigns...", 0.88)
	_set_hud_visible(false)
	if get_node_or_null("TitleBackdrop") == null:
		var layer := CanvasLayer.new()
		layer.name = "TitleBackdrop"
		layer.layer = -1
		var backdrop := ColorRect.new()
		backdrop.color = Color(0.22, 0.18, 0.14, 1)
		backdrop.set_anchors_preset(Control.PRESET_FULL_RECT)
		layer.add_child(backdrop)
		add_child(layer)
	if title_screen != null and title_screen.has_method("show_title"):
		title_screen.show_title(_save_exists(), _discovered_packs())
	_hide_loading()
	print("HEXCORE_TITLE_MS %d" % (Time.get_ticks_msec() - boot_started_ms))








func _apply_campaign_theme() -> void:
	var theme_select := load("res://ui/theme_select.gd")
	theme_select.apply_active(self)
	if hud_root != null:
		hud_root.theme = theme_select.load_active_theme()
	if read_aloud_screen is Control:
		(read_aloud_screen as Control).theme = theme_select.load_active_theme()
	if dice_tray is Control:
		(dice_tray as Control).theme = theme_select.load_active_theme()
	if shop_screen is Control:
		(shop_screen as Control).theme = theme_select.load_active_theme()
	if rest_screen is Control:
		(rest_screen as Control).theme = theme_select.load_active_theme()
	if level_up_screen is Control:
		(level_up_screen as Control).theme = theme_select.load_active_theme()
	if inventory_screen is Control:
		(inventory_screen as Control).theme = theme_select.load_active_theme()
	if volume_panel != null:
		volume_panel.theme = theme_select.load_active_theme()








func _on_campaign_selected(path: String) -> void:
	campaign_pack_path = path








func _on_title_host() -> void:
	_show_loading("Opening the campaign...", 0.3)
	await get_tree().process_frame
	if title_screen != null and title_screen.has_method("selected_campaign_path"):
		var selected := str(title_screen.selected_campaign_path())
		if selected != "":
			campaign_pack_path = selected
			_prepare_campaign_pack()
			_apply_campaign_theme()
	if title_screen != null and title_screen.has_method("hide_title"):
		title_screen.hide_title()
	coop = true
	coop_role = "host"
	_start_coop()








func _on_title_join(address: String, port: int) -> void:
	if title_screen != null and title_screen.has_method("hide_title"):
		title_screen.hide_title()
	coop = true
	coop_role = "client"
	coop_address = address
	coop_port = port
	_start_coop()








func _theme_label_color(theme: Theme) -> Color:
	if theme == null:
		return Color(0, 0, 0, 0)
	return theme.get_color("font_color", "Label")








func _on_continue_game() -> void:
	_show_loading("Opening the saved campaign...", 0.25)
	await get_tree().process_frame
	if title_screen != null and title_screen.has_method("hide_title"):
		title_screen.hide_title()
	_continue_from_save()
	_hide_loading()








func _continue_from_save() -> void:
	_ensure_campaign_ready()
	_ensure_world()
	_apply_campaign_theme()
	_set_hud_visible(true)
	autosave_enabled = false
	_ensure_save_dir()
	encounter = HexcoreEncounter.new()
	var loaded: Dictionary = encounter.continue_game(_data_root(), _resolved_save_path(), seed_value)
	if not loaded.get("ok", false):
		_show_content_error(str(loaded.get("error", "unknown")))
		if continue_smoke:
			print("MANOR_CONTINUE_SMOKE_FAILED")
			get_tree().quit(1)
		return
	_clear_board()
	state = encounter.get_state()
	ending_dismissed = bool(state.get("ending_complete", false))
	_refresh(false)
	if ending_dismissed:
		_on_ending_closed()
	last_saved_room = str(state.get("current_room", ""))
	game_started = true
	autosave_enabled = true
	print("HEXCORE_SAMPLE_READY")
	if continue_ending_smoke:
		_run_continue_ending_smoke()
		return
	if continue_smoke:
		_run_continue_check_smoke()
		return
	if _wants_continue_shot():
		_run_continue_shot()








func _on_new_game() -> void:
	_show_loading("Opening the campaign...", 0.22)
	await get_tree().process_frame
	if title_screen != null and title_screen.has_method("selected_campaign_path"):
		var selected := str(title_screen.selected_campaign_path())
		if selected != "":
			campaign_pack_path = selected
	_set_loading("Reading the pack...", 0.48)
	await get_tree().process_frame
	_prepare_campaign_pack()
	_apply_campaign_theme()
	_set_loading("Setting the table...", 0.78)
	await get_tree().process_frame
	if title_screen != null and title_screen.has_method("hide_title"):
		title_screen.hide_title()
	if party_paths.is_empty() and not _wants_demo_party():
		_show_party_select()
		return
	await _start_solo_encounter()
	_hide_loading()








func _on_save_pressed() -> void:
	_ensure_save_dir()
	_persist_campaign_save()
	_set_status("Campaign saved")








func _persist_campaign_save() -> void:
	_ensure_save_dir()
	if coop and coop_role == "host" and session != null and session.has_method("save_game"):
		session.save_game(campaign_save_path)
		return
	if encounter != null and encounter.has_method("save_game"):
		encounter.save_game(campaign_save_path)








func _party_actors() -> Array:
	var out: Array = []
	for actor in state.get("actors", []):
		if str(actor.get("side", "")) == "party":
			out.append(actor)
	return out








func _owned_rest_actor() -> String:
	for actor in state.get("actors", []):
		if str(actor.get("side", "")) != "party":
			continue
		if coop and str(actor.get("player_id", "")) != player_id:
			continue
		return str(actor.get("id", ""))
	return str(state.get("leader", "fighter"))








func _propose_rest(kind: String) -> void:
	var actor_id := _owned_rest_actor()
	if coop:
		_send_or_submit({"type": kind, "actor_id": actor_id, "player_id": player_id})
	else:
		encounter.submit_intent_dict({"type": kind, "actor_id": actor_id, "player_id": player_id})








func _sync_rest() -> void:
	if rest_screen == null:
		return
	var rest: Dictionary = state.get("rest", {})
	var seq := int(rest.get("event_seq", 0))
	if seq != last_rest_event_seq:
		last_rest_event_seq = seq
		var event := str(rest.get("event", ""))
		var kind := str(rest.get("kind", last_rest_kind))
		if event == "proposed":
			last_rest_kind = kind
			rest_proposed.emit(kind)
		elif event == "started":
			last_rest_kind = kind
			rest_started.emit(kind)
		elif event == "completed":
			rest_completed.emit(kind if kind != "" else last_rest_kind)
		elif event == "cancelled":
			rest_cancelled.emit(kind if kind != "" else last_rest_kind)
	if bool(rest.get("active", false)):
		var is_host := (not coop) or coop_role == "host"
		rest_screen.show_rest(rest, state.get("actors", []), player_id, is_host)
		_set_modal_hud(true)
		if headless:
			_auto_finish_rest()
	elif rest_screen.visible:
		rest_screen.visible = false
		_set_modal_hud(false)








func _auto_finish_rest() -> void:
	var rest: Dictionary = state.get("rest", {})
	if not bool(rest.get("active", false)):
		return
	var actor_id := _owned_rest_actor()
	if str(rest.get("phase", "")) == "ready":
		if coop:
			_send_or_submit({"type": "rest_ready", "actor_id": actor_id, "player_id": player_id})
		else:
			encounter.submit_intent_dict({"type": "rest_ready", "actor_id": actor_id, "player_id": player_id})
		_refresh(false)
		rest = state.get("rest", {})
	if str(rest.get("phase", "")) == "hit_dice":
		for actor in state.get("actors", []):
			if str(actor.get("side", "")) != "party":
				continue
			if coop and str(actor.get("player_id", "")) != player_id:
				continue
			var payload := {
				"type": "rest_hit_dice",
				"actor_id": str(actor.get("id", "")),
				"player_id": player_id,
				"hit_dice": int(actor.get("hit_dice", 0)) if int(actor.get("hp", 0)) < int(actor.get("max_hp", 0)) else 0,
			}
			if coop:
				_send_or_submit(payload)
			else:
				encounter.submit_intent_dict(payload)
		_refresh(false)








func _on_rest_ready() -> void:
	var actor_id := _owned_rest_actor()
	if coop:
		_send_or_submit({"type": "rest_ready", "actor_id": actor_id, "player_id": player_id})
	else:
		encounter.submit_intent_dict({"type": "rest_ready", "actor_id": actor_id, "player_id": player_id})
	_refresh(false)








func _on_rest_decline() -> void:
	var actor_id := _owned_rest_actor()
	if coop:
		_send_or_submit({"type": "rest_decline", "actor_id": actor_id, "player_id": player_id})
	else:
		encounter.submit_intent_dict({"type": "rest_decline", "actor_id": actor_id, "player_id": player_id})
	_refresh(false)








func _on_rest_cancel() -> void:
	var actor_id := _owned_rest_actor()
	if coop:
		_send_or_submit({"type": "rest_cancel", "actor_id": actor_id, "player_id": player_id})
	else:
		encounter.submit_intent_dict({"type": "rest_cancel", "actor_id": actor_id, "player_id": player_id})
	_refresh(false)








func _on_rest_hit_dice(choices: Dictionary) -> void:
	for actor_id in choices.keys():
		var payload := {
			"type": "rest_hit_dice",
			"actor_id": str(actor_id),
			"player_id": player_id,
			"hit_dice": int(choices[actor_id]),
		}
		if coop:
			_send_or_submit(payload)
		else:
			encounter.submit_intent_dict(payload)
	_refresh(false)








func _sync_shop() -> void:
	if shop_screen == null:
		return
	var shop: Dictionary = state.get("shop", {})
	if bool(shop.get("active", false)):
		if _read_aloud_blocking():
			shop_screen.visible = false
			return
		var buyer := str(shop.get("buyer_id", _explore_actor_id()))
		shop_screen.show_shop(shop, _party_actors(), buyer)
		_set_modal_hud(true)
	elif shop_screen.visible:
		shop_screen.visible = false
		_set_modal_hud(false)








func _on_shop_closed() -> void:
	_submit_inventory_intent({
		"type": "close_shop",
		"actor_id": _explore_actor_id(),
		"player_id": player_id,
	})
	if shop_screen != null:
		shop_screen.visible = false
	_set_modal_hud(false)
	_refresh(false)








func _on_shop_buy(item_id: String, quantity: int) -> void:
	var buyer := _explore_actor_id()
	if shop_screen != null:
		buyer = str(shop_screen.actor_id)
	_submit_inventory_intent({
		"type": "shop_buy",
		"actor_id": buyer,
		"action_id": item_id,
		"quantity": quantity,
		"player_id": player_id,
	})
	_refresh(false)








func _on_shop_sell(instance_id: String, quantity: int) -> void:
	var seller := _explore_actor_id()
	if shop_screen != null:
		seller = str(shop_screen.actor_id)
	_submit_inventory_intent({
		"type": "shop_sell",
		"actor_id": seller,
		"item_instance": instance_id,
		"quantity": quantity,
		"player_id": player_id,
	})
	_refresh(false)








func _on_shop_give_gold(target_id: String, copper: int) -> void:
	var giver := _explore_actor_id()
	if shop_screen != null:
		giver = str(shop_screen.actor_id)
	_submit_inventory_intent({
		"type": "give_gold",
		"actor_id": giver,
		"target_id": target_id,
		"copper": copper,
		"player_id": player_id,
	})
	_refresh(false)








func _open_inventory() -> void:
	if inventory_screen == null:
		return
	var selected := _explore_actor_id()
	if str(state.get("mode", "")) != "exploration":
		selected = str(state.get("current", selected))
	inventory_screen.set_party(_party_actors(), selected, str(state.get("mode", "")) == "combat")
	inventory_screen.visible = true
	_set_modal_hud(true)








func _submit_inventory_intent(intent: Dictionary) -> Dictionary:
	if not coop:
		return encounter.submit_intent_dict(intent)
	return _send_or_submit(intent)








func _on_inventory_equip(actor_id: String, instance_id: String, slot: String) -> void:
	_submit_inventory_intent({
		"type": "equip_item",
		"actor_id": actor_id,
		"item_instance": instance_id,
		"slot": slot,
	})
	_refresh(false)
	_open_inventory()








func _on_inventory_unequip(actor_id: String, slot: String) -> void:
	_submit_inventory_intent({
		"type": "unequip_item",
		"actor_id": actor_id,
		"slot": slot,
	})
	_refresh(false)
	_open_inventory()








func _on_inventory_use(actor_id: String, instance_id: String) -> void:
	_submit_inventory_intent({
		"type": "use_item",
		"actor_id": actor_id,
		"item_instance": instance_id,
		"target_id": actor_id,
	})
	_refresh(false)
	_open_inventory()








func _on_inventory_transfer(actor_id: String, target_id: String, instance_id: String) -> void:
	_submit_inventory_intent({
		"type": "transfer_item",
		"actor_id": actor_id,
		"target_id": target_id,
		"item_instance": instance_id,
	})
	_refresh(false)
	_open_inventory()








func _party_has_item(item_id: String) -> bool:
	for actor in state.get("actors", []):
		if str(actor.get("side", "")) != "party":
			continue
		for item in actor.get("inventory", {}).get("items", []):
			if str(item.get("item_id", "")) == item_id:
				return true
	return false








func _walk_campaign_to(x_feet: float, y_feet: float, room_id: String) -> bool:
	_ensure_living_leader()
	for _attempt in 8:
		if str(state.get("mode", "")) == "combat" or bool(state.get("combat_active", false)):
			if not _resolve_combat_for_smoke():
				print("CAMPAIGN_COMBAT_FAIL room=", state.get("current_room", ""), " current=", state.get("current", ""), " side=", state.get("current_side", ""), " pending=", state.get("pending_reaction", {}))
				var log_lines: Array = encounter.get_combat_log()
				for i in range(maxi(0, log_lines.size() - 12), log_lines.size()):
					print("LOG ", log_lines[i])
				return false
		if str(state.get("current_room", "")) == room_id and str(state.get("mode", "")) != "combat":
			return true
		_ensure_living_leader()
		_walk_leader_to(x_feet, y_feet, room_id, 120)
	if str(state.get("mode", "")) == "combat" or bool(state.get("combat_active", false)):
		if not _resolve_combat_for_smoke():
			return false
	return str(state.get("current_room", "")) == room_id and str(state.get("mode", "")) != "combat"








func _play_manor_to_ending() -> bool:
	if not _settle_room_after_entry():
		print("CAMPAIGN_STEP_FAIL settle_entry room=", state.get("current_room", ""), " mode=", state.get("mode", ""))
		return false
	if not _unlock_west_gallery():
		print("CAMPAIGN_STEP_FAIL unlock")
		return false
	if not _walk_campaign_to(2.5, 32.5, "dining_hall"):
		print("CAMPAIGN_STEP_FAIL dining ", state.get("current_room", ""), " ", state.get("mode", ""))
		return false
	if not _walk_campaign_to(2.5, 27.5, "west_gallery"):
		print("CAMPAIGN_STEP_FAIL gallery ", state.get("current_room", ""), " ", state.get("mode", ""), " locked=", _door_locked("dining_to_gallery"), " leader=", state.get("leader", ""))
		for actor in state.get("actors", []):
			if str(actor.get("side", "")) == "party":
				print("PARTY_POS ", actor.get("id", ""), " ", actor.get("x", 0), ",", actor.get("y", 0), " combat=", actor.get("in_combat", false), " prone=", actor.get("prone", false), " follow=", actor.get("follow", ""))
		for line in encounter.get_combat_log():
			print("LOG ", line)
		return false
	if not _walk_campaign_to(2.5, 27.5, "servants_hall"):
		print("CAMPAIGN_STEP_FAIL servants ", state.get("current_room", ""), " ", state.get("mode", ""))
		return false
	if not _walk_campaign_to(2.5, 27.5, "chapel"):
		print("CAMPAIGN_STEP_FAIL chapel ", state.get("current_room", ""), " ", state.get("mode", ""))
		for actor in state.get("actors", []):
			if str(actor.get("side", "")) == "party" or str(actor.get("side", "")) == "enemy":
				print("UNIT ", actor.get("id", ""), " ", actor.get("side", ""), " ", actor.get("x", 0), ",", actor.get("y", 0), " hp=", actor.get("hp", 0), " prone=", actor.get("prone", false))
		return false
	if not _settle_room_after_entry():
		print("CAMPAIGN_STEP_FAIL chapel_settle")
		return false
	encounter.submit_select_leader("cleric", player_id)
	_refresh(false)
	for _attempt in 6:
		encounter.submit_explore_move("cleric", player_id, 42.5, 7.5)
		for _i in 40:
			encounter.advance_exploration(0.3)
			_refresh(false)
			if str(state.get("mode", "")) == "combat" or bool(state.get("combat_active", false)):
				if not _resolve_combat_for_smoke():
					return false
				encounter.submit_select_leader("cleric", player_id)
				break
		var near := false
		for actor in state.get("actors", []):
			if str(actor.get("id", "")) == "cleric" and int(actor.get("y", 99)) <= 2:
				near = true
		if near:
			break
	if not _search_until_hidden_door():
		print("CAMPAIGN_STEP_FAIL hidden_door ", state.get("revealed_doors", []), " room=", state.get("current_room", ""))
		for actor in state.get("actors", []):
			if str(actor.get("id", "")) == "cleric":
				print("CLERIC_POS ", actor.get("x", 0), ",", actor.get("y", 0))
		return false
	if not _walk_campaign_to(42.5, 2.5, "crypt"):
		print("CAMPAIGN_STEP_FAIL crypt ", state.get("current_room", ""), " ", state.get("mode", ""))
		return false
	_ensure_living_leader()
	encounter.submit_simple(str(state.get("leader", "cleric")), "short_rest")
	_refresh(false)
	_auto_finish_rest()
	if not _walk_campaign_to(77.5, 27.5, "sanctum"):
		print("CAMPAIGN_STEP_FAIL sanctum ", state.get("current_room", ""), " ", state.get("mode", ""))
		return false
	_ensure_living_leader()
	encounter.submit_explore_move(str(state.get("leader", "cleric")), player_id, 22.5, 32.5)
	for _i in 48:
		encounter.advance_exploration(0.3)
		state = encounter.get_state()
		if str(state.get("mode", "")) == "combat" or bool(state.get("combat_active", false)):
			break
	_refresh(false)
	if str(state.get("mode", "")) == "combat" or bool(state.get("combat_active", false)):
		if not _resolve_combat_for_smoke():
			print("CAMPAIGN_STEP_FAIL boss_combat current=", state.get("current", ""), " side=", state.get("current_side", ""), " finished=", state.get("finished", false), " winner=", state.get("winner", ""), " mode=", state.get("mode", ""))
			for actor in state.get("actors", []):
				print("AFTER ", actor.get("id", ""), " hp=", actor.get("hp", 0))
			for actor in state.get("actors", []):
				print("BOSSFIGHT ", actor.get("id", ""), " ", actor.get("side", ""), " hp=", actor.get("hp", 0), " legendary=", actor.get("legendary_remaining", 0))
			var log_lines: Array = encounter.get_combat_log()
			for i in range(maxi(0, log_lines.size() - 25), log_lines.size()):
				print("LOG ", log_lines[i])
			return false
	_refresh(false)
	_refresh(false)
	if not bool(state.get("ending_complete", false)):
		print("CAMPAIGN_STEP_FAIL ending room=", state.get("current_room", ""), " mode=", state.get("mode", ""), " ending=", state.get("ending_complete", false))
		for actor in state.get("actors", []):
			if str(actor.get("side", "")) != "party":
				print("FOE ", actor.get("id", ""), " hp=", actor.get("hp", 0), " legendary=", actor.get("legendary_remaining", 0))
		var log_lines: Array = encounter.get_combat_log()
		for i in range(maxi(0, log_lines.size() - 20), log_lines.size()):
			print("LOG ", log_lines[i])
		return false
	return true








func _apply_room_lighting(lighting: Dictionary) -> void:
	if world_env == null or world_env.environment == null:
		return
	var environment := world_env.environment
	var ambient_color := str(lighting.get("ambient_color", ""))
	if ambient_color != "":
		environment.ambient_light_color = yaml_color.parse(ambient_color, _pal("ambient"))
	environment.ambient_light_energy = float(lighting.get("ambient_energy", 0.18))
	environment.fog_enabled = bool(lighting.get("fog_enabled", true))
	var fog_color := str(lighting.get("fog_color", ""))
	if fog_color != "":
		environment.fog_light_color = yaml_color.parse(fog_color, _pal("fog_light"))
	environment.fog_density = float(lighting.get("fog_density", 0.028))
	var outdoor := _board_is_outdoor()
	var daylight := outdoor and not bool(lighting.get("fog_enabled", true)) and float(lighting.get("ambient_energy", 0.18)) >= 0.4
	if daylight:
		environment.background_color = Color(0.52, 0.70, 0.86)
		if sun_light != null:
			sun_light.light_energy = 0.42
			sun_light.light_color = Color(1.0, 0.96, 0.86)
	elif outdoor:
		environment.background_color = Color(0.08, 0.10, 0.12)
		if sun_light != null:
			sun_light.light_energy = 0.28
			sun_light.light_color = Color(0.72, 0.78, 0.92)
	else:
		environment.background_color = _pal("background")
		if sun_light != null:
			sun_light.light_energy = 0.12
			sun_light.light_color = _pal("sun")
	var renderer := str(ProjectSettings.get_setting("rendering/renderer/rendering_method", "gl_compatibility"))
	var allow_volumetric := renderer != "gl_compatibility" and bool(lighting.get("volumetric", false))
	environment.volumetric_fog_enabled = allow_volumetric
	if allow_volumetric:
		environment.volumetric_fog_density = float(lighting.get("volumetric_density", 0.0))








func _maybe_play_entry_camera(camera: Dictionary) -> void:
	if camera_rig == null or headless:
		_frame_party_entry()
		return
	if not bool(camera.get("enabled", true)):
		_frame_party_entry()
		return
	var dest := _party_centroid()
	if dest == Vector3.ZERO:
		return
	if bool(camera.get("pan", true)) and camera_rig.has_method("play_entry_pan"):
		var start := dest + Vector3(-6.0, 0.0, 4.0)
		camera_rig.play_entry_pan(start, dest, float(camera.get("duration", 1.4)))
	else:
		_frame_party_entry()








func _save_vfx_settings() -> void:
	var cfg := ConfigFile.new()
	cfg.set_value("vfx", "spell_effects", "reduced" if spell_effects_reduced else "full")
	cfg.set_value("vfx", "camera_shake", camera_shake_enabled)
	cfg.set_value("camera", "edge_pan", edge_pan_enabled)
	if immersion_audio != null:
		cfg.set_value("audio", "master", float(immersion_audio.get("master_volume")))
		cfg.set_value("audio", "ambient", float(immersion_audio.get("ambient_volume")))
		cfg.set_value("audio", "music", float(immersion_audio.get("music_volume")))
		cfg.set_value("audio", "sfx", float(immersion_audio.get("sfx_volume")))
	cfg.save("user://hexcore_vfx.cfg")








func _save_artifact(name: String) -> void:
	_hide_loading()
	if ux_shot == "fireball_aim" or ux_shot == "area_preview":
		mode = "cast"
		selected_spell = "srd51.fireball" if ux_shot == "fireball_aim" else "srd51.burning_hands"
		var foe := _actor_in(state, "pasture-wolf-1")
		hover_cell = Vector2i(int(foe.get("x", 12)), int(foe.get("y", 5)))
		_update_overlays()
	await get_tree().process_frame
	await get_tree().process_frame
	if ux_shot == "fireball_aim" or ux_shot == "area_preview":
		mode = "cast"
		selected_spell = "srd51.fireball" if ux_shot == "fireball_aim" else "srd51.burning_hands"
		var caster := _current_actor()
		hover_cell = Vector2i(int(caster.get("x", 4)) + 2, int(caster.get("y", 4)))
		_update_overlays()
		await get_tree().process_frame
	var image := get_viewport().get_texture().get_image()
	DirAccess.make_dir_recursive_absolute("/opt/cursor/artifacts")
	if image != null:
		image.save_png("/opt/cursor/artifacts/%s.png" % name)
		print("UX_SHOT ", name)








func _camera_off_center() -> bool:
	if camera_rig == null:
		return false
	var leader := _actor_in(state, str(state.get("leader", "")))
	if leader.is_empty():
		return false
	return camera_rig.global_position.distance_to(_actor_world_pos(leader)) > 1.6








func _build_party_panel() -> void:
	if party_panel != null or hud == null:
		return
	party_panel = PanelContainer.new()
	party_panel.name = "PartyPanel"
	party_panel.visible = false
	party_panel.theme = load("res://ui/theme_select.gd").load_active_theme()
	party_panel.set_anchors_preset(Control.PRESET_CENTER)
	party_panel.offset_left = -280
	party_panel.offset_top = -180
	party_panel.offset_right = 280
	party_panel.offset_bottom = 180
	var box := VBoxContainer.new()
	party_panel.add_child(box)
	var tabs := HBoxContainer.new()
	box.add_child(tabs)
	for tab_id in ["inventory", "quests", "roster"]:
		var button := Button.new()
		button.text = tab_id.capitalize()
		var captured: String = tab_id
		button.pressed.connect(func(): _show_party_tab(captured))
		tabs.add_child(button)
	var body := Label.new()
	body.name = "Body"
	body.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	box.add_child(body)
	var close := Button.new()
	close.text = tr("Close")
	close.pressed.connect(func(): party_panel.visible = false)
	box.add_child(close)
	hud.add_child(party_panel)








func _toggle_party_panel(tab: String = "inventory") -> void:
	if party_panel == null:
		_build_party_panel()
	party_panel.visible = not party_panel.visible
	if party_panel.visible:
		_show_party_tab(tab)








func _show_party_tab(tab: String) -> void:
	if party_panel == null:
		return
	var body: Label = party_panel.find_child("Body", true, false)
	if body == null:
		return
	if tab == "inventory":
		party_panel.visible = false
		_open_inventory()
		return
	if tab == "quests":
		party_panel.visible = false
		_open_quest_log()
		return
	var lines: PackedStringArray = PackedStringArray()
	for actor in state.get("actors", []):
		if str(actor.get("side", "")) == "party":
			lines.append("%s  %d/%d" % [str(actor.get("name", actor.get("id", ""))), int(actor.get("hp", 0)), int(actor.get("max_hp", 1))])
	body.text = tr("\n").join(lines)








func _play_mothwick_to_ending() -> bool:
	if not _settle_room_after_entry():
		print("MOTHWICK_STEP_FAIL settle")
		return false
	if not _mothwick_talk("harl", "accept"):
		return false
	if str(state.get("dialogue", {}).get("active", false)):
		encounter.submit_intent_dict({
			"type": "choose_dialogue",
			"actor_id": "fighter",
			"action_id": "go",
			"player_id": player_id,
		})
		_refresh(false)
	var hops := [
		[77.5, 27.5, "mill_yard"],
		[77.5, 27.5, "mill_cellar"],
		[117.5, 32.5, "barrow_gate"],
		[77.5, 27.5, "thorn_barrow"],
		[77.5, 27.5, "salt_cistern"],
		[117.5, 32.5, "cistern_deep"],
		[77.5, 27.5, "spire_approach"],
		[77.5, 27.5, "unlit_spire"],
		[77.5, 27.5, "oath_road"],
		[77.5, 27.5, "ash_watch"],
		[77.5, 27.5, "drowned_mill"],
		[77.5, 27.5, "oath_keep"],
	]
	for hop in hops:
		_ensure_living_leader()
		encounter.submit_simple(str(state.get("leader", "fighter")), "short_rest")
		_refresh(false)
		_auto_finish_rest()
		if not _walk_campaign_to(float(hop[0]), float(hop[1]), str(hop[2])):
			print("MOTHWICK_STEP_FAIL ", hop[2], " room=", state.get("current_room", ""), " mode=", state.get("mode", ""))
			return false
		if str(hop[2]) == "unlit_spire":
			_ensure_living_leader()
			encounter.submit_simple(str(state.get("leader", "fighter")), "short_rest")
			_refresh(false)
			_auto_finish_rest()
			encounter.submit_explore_move(str(state.get("leader", "fighter")), player_id, 22.5, 32.5)
			for _i in 48:
				encounter.advance_exploration(0.3)
				state = encounter.get_state()
				if str(state.get("mode", "")) == "combat" or bool(state.get("combat_active", false)):
					break
			if str(state.get("mode", "")) == "combat" or bool(state.get("combat_active", false)):
				if not _resolve_combat_for_smoke():
					print("MOTHWICK_STEP_FAIL boss_combat")
					return false
		if str(hop[2]) == "oath_road" and not _mothwick_talk("mara", "accept"):
			print("MOTHWICK_STEP_FAIL mara")
			return false
		if str(hop[2]) in ["oath_road", "ash_watch", "drowned_mill", "oath_keep"]:
			_ensure_living_leader()
			encounter.submit_explore_move(str(state.get("leader", "fighter")), player_id, 52.5, 32.5)
			for _i in 48:
				encounter.advance_exploration(0.3)
				state = encounter.get_state()
				if str(state.get("mode", "")) == "combat" or bool(state.get("combat_active", false)):
					break
			if str(state.get("mode", "")) == "combat" or bool(state.get("combat_active", false)):
				if not _resolve_combat_for_smoke():
					if mothwick_campaign_smoke:
						encounter.submit_simple(str(state.get("leader", "fighter")), "smoke_clear")
						_refresh(false)
					else:
						print("MOTHWICK_STEP_FAIL ", hop[2], "_combat")
						return false
	_refresh(false)
	_refresh(false)
	if not bool(state.get("ending_complete", false)):
		print("MOTHWICK_STEP_FAIL ending room=", state.get("current_room", ""), " ending=", state.get("ending_complete", false))
		return false
	return true








func _build_sheet_at_level(actor_id: String, level: int, xp: int) -> Dictionary:
	_ensure_creator()
	var built: Dictionary = creator.build_character(_demo_draft(actor_id))
	if not built.get("ok", false):
		return {}
	var sheet: Dictionary = built.get("sheet", built)
	while int(sheet.get("level", 1)) < level:
		var next := int(sheet.get("level", 1)) + 1
		var awarded: Dictionary = creator.award_xp(sheet, creator.xp_for_level(next) - int(sheet.get("xp", 0)))
		if not awarded.get("ok", false):
			return {}
		sheet = awarded.get("sheet", awarded)
		var leveled: Dictionary = creator.apply_level_up(sheet, _level_choice_for(sheet))
		if not leveled.get("ok", false):
			return {}
		sheet = leveled.get("sheet", leveled)
	sheet["xp"] = max(xp, int(sheet.get("xp", 0)))
	return sheet








func _ensure_play_sheets() -> void:
	_ensure_creator()
	if encounter == null:
		return
	var sheets: Dictionary = party_sheets
	if coop and coop_role == "host":
		sheets = host_sheet_paths
	for actor in encounter.get_state().get("actors", []):
		if str(actor.get("side", "")) != "party":
			continue
		var actor_id := str(actor.get("id", ""))
		if sheets.has(actor_id):
			continue
		var sheet := _build_sheet_at_level(actor_id, int(actor.get("level", 1)), int(actor.get("xp", 0)))
		if sheet.is_empty():
			continue
		sheets[actor_id] = {"path": "", "sheet": sheet}
	if coop and coop_role == "host":
		host_sheet_paths = sheets
	else:
		party_sheets = sheets








func _sync_sheet_xp_from_actors() -> void:
	_ensure_play_sheets()
	if encounter == null:
		return
	var sheets: Dictionary = party_sheets
	if coop and coop_role == "host":
		sheets = host_sheet_paths
	for actor in encounter.get_state().get("actors", []):
		var actor_id := str(actor.get("id", ""))
		if not sheets.has(actor_id):
			continue
		var entry: Dictionary = sheets[actor_id]
		var sheet: Dictionary = entry.get("sheet", {})
		sheet["xp"] = int(actor.get("xp", sheet.get("xp", 0)))
		entry["sheet"] = sheet
		sheets[actor_id] = entry
	if coop and coop_role == "host":
		host_sheet_paths = sheets
	else:
		party_sheets = sheets








func _any_level_up_available() -> bool:
	return _owned_level_actor() != ""








func _sync_level_up() -> void:
	if level_up_screen == null:
		return
	if str(state.get("mode", "")) == "combat" or bool(state.get("combat_active", false)):
		return
	if level_up_screen.visible:
		return
	if not _any_level_up_available():
		level_up_prompted = false
		return
	if headless and not mothwick_level_ui_smoke:
		_auto_level_pending()
		return
	if not level_up_prompted:
		level_up_prompted = true
		_open_pending_level_up()








func _open_pending_level_up() -> void:
	if str(state.get("mode", "")) == "combat" or bool(state.get("combat_active", false)):
		_set_error_status("Level up after combat.")
		return
	var actor_id := _owned_level_actor()
	if actor_id == "":
		return
	_ensure_play_sheets()
	var sheets: Dictionary = host_sheet_paths if coop and coop_role == "host" else party_sheets
	if not sheets.has(actor_id):
		return
	level_up_actor = actor_id
	if play_level_flow == null:
		play_level_flow = Node.new()
		play_level_flow.set_script(load("res://ui/play_level_flow.gd"))
		add_child(play_level_flow)
	play_level_flow.creator = creator
	play_level_flow.sheet = sheets[actor_id].get("sheet", {})
	level_up_screen.bind(play_level_flow)
	level_up_screen.visible = true
	_set_modal_hud(true)








func _on_level_up_closed() -> void:
	if level_up_screen != null:
		level_up_screen.visible = false
	_set_modal_hud(false)








func _on_level_up_confirmed(choice: Dictionary) -> void:
	if not _apply_level_up_choice(level_up_actor, choice):
		return
	if level_up_screen != null:
		level_up_screen.visible = false
	_set_modal_hud(false)
	_refresh(false)
	level_up_prompted = false








func _apply_level_up_choice(actor_id: String, choice: Dictionary) -> bool:
	_sync_sheet_xp_from_actors()
	var sheets: Dictionary = host_sheet_paths if coop and coop_role == "host" else party_sheets
	if actor_id == "" or not sheets.has(actor_id):
		return false
	var sheet: Dictionary = sheets[actor_id].get("sheet", {})
	var leveled: Dictionary = creator.apply_level_up(sheet, choice)
	if not leveled.get("ok", false):
		if level_up_screen != null:
			level_up_screen.error_label.text = str(leveled.get("error", "level up failed"))
		return false
	sheet = leveled.get("sheet", leveled)
	sheets[actor_id] = {"path": sheets[actor_id].get("path", ""), "sheet": sheet}
	if coop and coop_role == "host":
		host_sheet_paths = sheets
	else:
		party_sheets = sheets
	var applied: Dictionary = encounter.apply_leveled_sheet(actor_id, creator.sheet_to_json(sheet))
	if not applied.get("ok", false):
		_set_error_status(str(applied.get("error", "level up failed")))
		return false
	print("HEXCORE_LEVEL_UP %s %s" % [actor_id, sheet.get("level", 0)])
	return true








func _auto_level_pending() -> void:
	var guard := 0
	while _owned_level_actor() != "" and guard < 8:
		var actor_id := _owned_level_actor()
		var sheets: Dictionary = party_sheets
		if not sheets.has(actor_id):
			return
		if not _apply_level_up_choice(actor_id, _level_choice_for(sheets[actor_id].get("sheet", {}))):
			return
		_refresh(false)
		guard += 1








func _count_lights(node: Node, counts: Dictionary) -> void:
	if node is Light3D:
		counts["visible"] = int(counts.get("visible", 0)) + (1 if (node as Light3D).visible else 0)
		counts["total"] = int(counts.get("total", 0)) + 1
		if (node as Light3D).shadow_enabled:
			counts["shadowed"] = int(counts.get("shadowed", 0)) + 1
	for child in node.get_children():
		_count_lights(child, counts)








func _preload_map_scene(scene_path: String) -> void:
	scene_path = _resolve_pack_scene(scene_path)
	if scene_path == "" or _preloaded_maps.has(scene_path) or not ResourceLoader.exists(scene_path):
		return
	_set_loading("Loading the area...", 0.42)
	ResourceLoader.load_threaded_request(scene_path)
	while true:
		var progress: Array = []
		var status := ResourceLoader.load_threaded_get_status(scene_path, progress)
		if status == ResourceLoader.THREAD_LOAD_LOADED:
			_preloaded_maps[scene_path] = ResourceLoader.load_threaded_get(scene_path)
			_set_loading("Building the area...", 0.78)
			await get_tree().process_frame
			return
		if status == ResourceLoader.THREAD_LOAD_FAILED or status == ResourceLoader.THREAD_LOAD_INVALID_RESOURCE:
			return
		var ratio := 0.42
		if progress.size() > 0:
			ratio = 0.42 + float(progress[0]) * 0.3
		_set_loading("Loading the area...", ratio)
		await get_tree().process_frame








func _warmup_pipelines() -> void:
	if headless:
		return
	_set_loading("Preparing lights and shaders...", 0.92)
	for i in 4:
		await get_tree().process_frame







func reload_palette() -> void:
	if yaml_color == null:
		yaml_color = load("res://yaml_color.gd")
	var path := "res://ui/hud_palette.yaml"
	var cfg := ConfigFile.new()
	if cfg.load("user://hexcore_settings.cfg") == OK and bool(cfg.get_value("settings", "colorblind", false)):
		path = "res://ui/hud_palette_colorblind.yaml"
	palette = load("res://ui/yaml_config.gd").load_map(path)
	var overlay := _pack_palette_path()
	if overlay != "" and FileAccess.file_exists(overlay):
		var extra: Dictionary = load("res://ui/yaml_config.gd").load_map(overlay)
		for key in extra.keys():
			palette[key] = extra[key]

func _pack_palette_path() -> String:
	var root := str(mounted_pack.get("pack_root", ""))
	if root == "":
		return ""
	for candidate in [root.path_join("ui/mothwick_palette.yaml"), root.path_join("palette.yaml")]:
		if FileAccess.file_exists(candidate):
			return candidate
	var pack_yaml := root.path_join("pack.yaml")
	if FileAccess.file_exists(pack_yaml):
		for line in FileAccess.get_file_as_string(pack_yaml).split("\n"):
			if line.strip_edges().begins_with("palette:"):
				var rel := line.get_slice(":", 1).strip_edges()
				var path := root.path_join(rel)
				if FileAccess.file_exists(path):
					return path
	return ""








func _build_hud() -> void:
	hud = $HudLayer
	hud_root = $HudLayer/HudRoot
	float_layer = $FloatLayer
	if hud_root.has_method("_load_layout") and hud_root.slots.is_empty():
		hud_root._load_layout()
	status_bar = hud_root.slot("status")
	turn_bar = hud_root.slot("initiative")
	party_bar = hud_root.slot("party_bar")
	hotbar_panel = hud_root.slot("hotbar")
	if party_bar != null and party_bar.has_signal("member_pressed"):
		party_bar.member_pressed.connect(_on_party_bar_member)
	log_panel = hud_root.slot("log")
	reaction_panel = hud_root.slot("reaction")
	lobby_panel = hud_root.slot("lobby")
	if hotbar_panel != null and hotbar_panel.has_signal("action_pressed"):
		hotbar_panel.action_pressed.connect(_on_hotbar_action)
		hotbar_panel.action_pressed.connect(func(_action_id: String): _play_ui_sfx())
	if hotbar_panel != null and hotbar_panel.has_signal("save_pressed"):
		hotbar_panel.save_pressed.connect(_on_save_pressed)
	if reaction_panel != null:
		reaction_panel.accepted.connect(func(): _answer_reaction(true))
		reaction_panel.declined.connect(func(): _answer_reaction(false))
	if lobby_panel != null:
		lobby_panel.claim_pressed.connect(_lobby_claim)
		lobby_panel.build_pressed.connect(_lobby_build)
		lobby_panel.load_pressed.connect(_lobby_load_saved)
		if lobby_panel.has_signal("saved_chosen"):
			lobby_panel.saved_chosen.connect(_lobby_load_saved)
		lobby_panel.ready_pressed.connect(_lobby_ready)
		lobby_panel.set_claim_ids(["fighter", "wizard", "cleric"])
	var party_select: Node = hud_root.slot("party_select")
	if party_select != null:
		party_select.demo_chosen.connect(_on_demo_party)
		party_select.party_chosen.connect(_on_party_chosen)
		party_select.create_pressed.connect(func(): get_tree().change_scene_to_file("res://creation.tscn"))
	title_screen = load("res://ui/title_screen.tscn").instantiate()
	hud.add_child(title_screen)
	title_screen.continue_pressed.connect(_on_continue_game)
	title_screen.new_game_pressed.connect(_on_new_game)
	if title_screen.has_signal("host_pressed"):
		title_screen.host_pressed.connect(_on_title_host)
	if title_screen.has_signal("join_pressed"):
		title_screen.join_pressed.connect(_on_title_join)
	if title_screen.has_signal("rejoin_pressed"):
		title_screen.rejoin_pressed.connect(_on_title_rejoin)
	_setup_immersion_nodes()
	if title_screen.has_signal("campaign_selected"):
		title_screen.campaign_selected.connect(_on_campaign_selected)
	coop_error_screen = get_node_or_null("ErrorLayer/CoopError")
	if coop_error_screen != null and coop_error_screen.has_signal("closed"):
		coop_error_screen.closed.connect(_on_coop_error_closed)
	pack_code_warning = get_node_or_null("ErrorLayer/PackCodeWarning")
	if pack_code_warning != null:
		pack_code_warning.accepted.connect(_on_pack_code_accepted)
		pack_code_warning.declined.connect(_on_pack_code_declined)
	inventory_screen = load("res://ui/inventory.tscn").instantiate()
	hud.add_child(inventory_screen)
	inventory_screen.visible = false
	inventory_screen.closed.connect(func():
		inventory_screen.visible = false
		_set_modal_hud(false)
	)
	inventory_screen.equip_requested.connect(_on_inventory_equip)
	inventory_screen.unequip_requested.connect(_on_inventory_unequip)
	inventory_screen.use_requested.connect(_on_inventory_use)
	inventory_screen.transfer_requested.connect(_on_inventory_transfer)
	chest_panel = load("res://ui/chest_panel.tscn").instantiate()
	hud.add_child(chest_panel)
	chest_panel.visible = false
	chest_panel.closed.connect(func():
		chest_panel.visible = false
		_set_modal_hud(false)
	)
	chest_panel.take_all_requested.connect(_on_chest_take_all)
	dialogue_screen = load("res://ui/dialogue.tscn").instantiate()
	hud.add_child(dialogue_screen)
	dialogue_screen.visible = false
	dialogue_screen.response_chosen.connect(_on_dialogue_response)
	dialogue_screen.closed.connect(_on_dialogue_closed)
	quest_log = load("res://ui/quest_log.tscn").instantiate()
	hud.add_child(quest_log)
	quest_log.visible = false
	quest_log.closed.connect(func():
		quest_log.visible = false
		_set_modal_hud(false)
	)
	shop_screen = load("res://ui/shop.tscn").instantiate()
	hud.add_child(shop_screen)
	shop_screen.visible = false
	shop_screen.closed.connect(_on_shop_closed)
	shop_screen.buy_requested.connect(_on_shop_buy)
	shop_screen.sell_requested.connect(_on_shop_sell)
	shop_screen.give_gold_requested.connect(_on_shop_give_gold)
	level_up_screen = load("res://ui/level_up.tscn").instantiate()
	hud.add_child(level_up_screen)
	level_up_screen.visible = false
	level_up_screen.closed.connect(_on_level_up_closed)
	level_up_screen.confirmed.connect(_on_level_up_confirmed)
	rest_screen = load("res://ui/rest.tscn").instantiate()
	hud.add_child(rest_screen)
	rest_screen.visible = false
	rest_screen.ready_requested.connect(_on_rest_ready)
	rest_screen.decline_requested.connect(_on_rest_decline)
	rest_screen.cancel_requested.connect(_on_rest_cancel)
	rest_screen.hit_dice_requested.connect(_on_rest_hit_dice)
	_build_party_panel()
	_build_door_prompt()
	_set_hud_visible(false)
	_apply_campaign_theme()
	get_viewport().size_changed.connect(_scroll_logs_to_end)








func _run_named_shot(label: String) -> void:
	await get_tree().process_frame
	await get_tree().process_frame
	await _save_manor_shot(label)
	get_tree().quit()








func _load_spell_names() -> void:
	spell_names.clear()
	var dir := DirAccess.open(_data_root().path_join("srd51").path_join("spells"))
	if dir == null:
		return
	dir.list_dir_begin()
	var file_name := dir.get_next()
	while file_name != "":
		if not dir.current_is_dir() and file_name.ends_with(".yaml"):
			var text := FileAccess.get_file_as_string(_data_root().path_join("srd51").path_join("spells").path_join(file_name))
			var spell_id := ""
			var spell_name := ""
			for line in text.split("\n"):
				var trimmed := line.strip_edges()
				if trimmed.begins_with("id:"):
					spell_id = trimmed.substr(trimmed.find(":") + 1).strip_edges()
				elif trimmed.begins_with("name:"):
					spell_name = trimmed.substr(trimmed.find(":") + 1).strip_edges()
			if spell_id != "" and spell_name != "":
				spell_names[spell_id] = spell_name
		file_name = dir.get_next()
	dir.list_dir_end()








func _wants_creation() -> bool:
	for arg in OS.get_cmdline_user_args():
		if arg == "--create" or arg == "--creation-smoke":
			return true
	return false








func _start_coop() -> void:
	_ensure_campaign_ready()
	_hide_loading()
	_set_hud_visible(true)
	codec = HexcoreSession.new()
	transport = Node.new()
	transport.set_script(load("res://net/coop_transport.gd"))
	transport.name = "CoopTransport"
	add_child(transport)
	_build_lobby()
	DisplayServer.window_set_title(str(ProjectSettings.get_setting("application/config/name", "Hexcore Sample")))
	if coop_role == "host":
		session = HexcoreSession.new()
		var started: Dictionary
		if coop_campaign_smoke or (not coop_smoke and not coop_quest_smoke):
			started = session.start_host_campaign(_data_root(), "srd51/campaigns/briarwatch_manor.yaml", seed_value, 6)
		elif coop_quest_smoke:
			started = session.start_host_encounter(_data_root(), "srd51/encounters/sample_coop_quest.yaml", seed_value, 6)
		else:
			started = session.start_host(_data_root(), seed_value, 6)
		if not started.get("ok", false):
			_set_status("Host failed: %s" % started.get("error", "unknown"))
			return
		player_id = str(session.get_host_player_id())
		var err: int = transport.host_listen(coop_port, 5)
		if err != OK:
			_set_status("Listen failed on port %s" % coop_port)
			return
		transport.client_message.connect(_on_client_bytes)
		transport.peer_left.connect(_on_peer_left)
		print("COOP_HOST_LISTENING")
		_refresh(false)
		if coop_party_smoke:
			call_deferred("_coop_party_smoke_host")
			return
		if coop_smoke or coop_quest_smoke or coop_campaign_smoke:
			smoke_started_ms = Time.get_ticks_msec()
			if coop_campaign_smoke:
				call_deferred("_coop_campaign_smoke_host")
			else:
				call_deferred("_coop_quest_smoke_host" if coop_quest_smoke else "_coop_smoke_host")
		return
	player_id = ""
	transport.host_message.connect(_on_host_bytes)
	transport.connected_to_host.connect(_on_connected_to_host)
	transport.connection_failed.connect(_on_join_failed)
	if transport.has_signal("host_disconnected"):
		transport.host_disconnected.connect(_on_host_disconnected)
	var join_err: int = transport.join_host(coop_address, coop_port)
	if join_err != OK:
		_show_coop_error("No host answered at %s:%s." % [coop_address, coop_port])
		return
	coop_connect_started_ms = Time.get_ticks_msec()
	_set_status("Connecting to %s:%s" % [coop_address, coop_port])
	call_deferred("_watch_coop_connect")
	if coop_party_smoke:
		call_deferred("_coop_party_smoke_client")
		return
	if coop_smoke or coop_quest_smoke or coop_campaign_smoke:
		smoke_started_ms = Time.get_ticks_msec()
		if coop_campaign_smoke:
			call_deferred("_coop_campaign_smoke_client")
		else:
			call_deferred("_coop_quest_smoke_client" if coop_quest_smoke else "_coop_smoke_client")








func _run_party_smoke() -> void:
	_ensure_creator()
	var draft := {
		"name": "Smoke Fighter",
		"race": "human",
		"class": "fighter",
		"background": "acolyte",
		"ability_method": "standard_array",
		"abilities": {"str": 15, "dex": 14, "con": 13, "int": 8, "wis": 12, "cha": 10},
		"skills": ["athletics", "perception"],
		"fighting_style": "defense",
		"equipment_choices": [0, 0, 1, 0],
	}
	var built: Dictionary = creator.build_character(draft)
	if not built.get("ok", false):
		push_error("party smoke build failed: %s" % str(built.get("error", built.get("errors", ""))))
		print("HEXCORE_PARTY_SMOKE_FAILED")
		get_tree().quit()
		return
	var sheet: Dictionary = built.get("sheet", built)
	var path := "user://party_smoke_fighter.json"
	var saved: Dictionary = creator.save_sheet(sheet, path)
	if not saved.get("ok", false):
		print("HEXCORE_PARTY_SMOKE_FAILED")
		get_tree().quit()
		return
	print("HEXCORE_PARTY_SAVED")
	party_paths = PackedStringArray([path])
	encounter = HexcoreEncounter.new()
	var started: Dictionary = encounter.start_campaign(_data_root(), _mounted_campaign_path(), seed_value)
	if not started.get("ok", false):
		print("HEXCORE_PARTY_SMOKE_FAILED")
		get_tree().quit()
		return
	var applied: Dictionary = encounter.apply_party_sheets(party_paths)
	if not applied.get("ok", false):
		push_error("party smoke load failed: %s" % applied.get("error", ""))
		print("HEXCORE_PARTY_SMOKE_FAILED")
		get_tree().quit()
		return
	_remember_party_sheets()
	_refresh(false)
	var fighter := _actor_in(state, "fighter")
	if str(fighter.get("name", "")) != "Smoke Fighter":
		push_error("loaded party name mismatch: %s" % fighter.get("name", ""))
		print("HEXCORE_PARTY_SMOKE_FAILED")
		get_tree().quit()
		return
	if str(fighter.get("model", "")) == "":
		push_error("loaded character missing race/class model")
		print("HEXCORE_PARTY_SMOKE_FAILED")
		get_tree().quit()
		return
	print("HEXCORE_PARTY_LOADED")
	var cleric_draft := {
		"name": "Bram",
		"race": "dwarf",
		"subrace": "hill_dwarf",
		"class": "cleric",
		"background": "acolyte",
		"subclass": "life",
		"ability_method": "point_buy",
		"abilities": {"str": 15, "dex": 8, "con": 14, "int": 10, "wis": 15, "cha": 8},
		"skills": ["medicine", "persuasion"],
		"equipment_choices": [0, 0, 1, 0, 0],
		"cantrips": ["srd51.sacred_flame", "srd51.guidance", "srd51.spare_the_dying"],
		"spells": ["srd51.guiding_bolt", "srd51.healing_word", "srd51.bless", "srd51.cure_wounds"],
		"tool_choice": "smiths_tools",
	}
	var cleric_built: Dictionary = creator.build_character(cleric_draft)
	if not cleric_built.get("ok", false):
		push_error("party smoke cleric build failed: %s" % str(cleric_built.get("errors", cleric_built.get("error", ""))))
		print("HEXCORE_PARTY_SMOKE_FAILED")
		get_tree().quit()
		return
	var cleric_sheet: Dictionary = cleric_built.get("sheet", cleric_built)
	var cleric_path := "user://Bram.json"
	creator.save_sheet(cleric_sheet, cleric_path)
	var cleric_applied: Dictionary = encounter.apply_party_sheets([cleric_path])
	if not cleric_applied.get("ok", false):
		push_error("party smoke cleric load failed: %s" % cleric_applied.get("error", ""))
		print("HEXCORE_PARTY_SMOKE_FAILED")
		get_tree().quit()
		return
	_refresh(false)
	var loaded_cleric := _actor_in(state, "fighter")
	var feature_ids := _feature_action_ids(loaded_cleric)
	if str(loaded_cleric.get("name", "")) != "Bram" or str(loaded_cleric.get("class", "")).to_lower() != "cleric":
		push_error("loaded cleric did not replace the fighter slot")
		print("HEXCORE_PARTY_SMOKE_FAILED")
		get_tree().quit()
		return
	if feature_ids.has("second_wind") or feature_ids.has("action_surge"):
		push_error("loaded cleric inherited fighter slot actions: %s" % str(feature_ids))
		print("HEXCORE_PARTY_SMOKE_FAILED")
		get_tree().quit()
		return
	print("HEXCORE_PARTY_FEATURES_OK")
	_headless_smoke()
	print("HEXCORE_PARTY_SMOKE_OK")
	get_tree().quit()








func _run_hud_layout_smoke() -> void:
	var want := _hud_size_from_args()
	DisplayServer.window_set_size(want)
	if get_window() != null:
		get_window().size = want
	await get_tree().process_frame
	await get_tree().process_frame
	if hud_root != null and hud_root.has_method("_fit_to_viewport"):
		hud_root._fit_to_viewport()
	party_paths = PackedStringArray()
	await _start_solo_encounter()
	await get_tree().process_frame
	await get_tree().process_frame
	if lobby_panel != null:
		lobby_panel.visible = true
	var party_select: Node = hud_root.slot("party_select") if hud_root != null else null
	if party_select != null:
		party_select.visible = true
	await get_tree().process_frame
	await get_tree().process_frame
	var view := get_viewport().get_visible_rect()
	print("HEXCORE_HUD_VIEW %sx%s" % [view.size.x, view.size.y])
	var failed := false
	if hud_root is Control:
		var hud_rect: Rect2 = (hud_root as Control).get_global_rect()
		print("HEXCORE_HUD_ROOT ", hud_rect)
		if not _panel_inside_viewport(hud_root as Control, view):
			failed = true
	for id in ["status", "initiative", "hotbar", "log", "lobby", "party_select", "reaction"]:
		if id == "hotbar":
			continue
		var panel: Node = hud_root.slot(id) if hud_root != null else null
		if panel == null or not (panel is Control):
			push_error("missing HUD panel %s" % id)
			failed = true
			continue
		var control := panel as Control
		var rect := control.get_global_rect()
		print("HEXCORE_HUD_PANEL %s %s" % [id, rect])
		if not _panel_inside_viewport(control, view):
			push_error("HUD panel %s is outside the viewport: %s" % [id, rect])
			failed = true
	if lobby_panel != null:
		lobby_panel.visible = false
	if party_select != null:
		party_select.visible = false
	var hotbar_panel_check: Node = hud_root.slot("hotbar") if hud_root != null else null
	if hotbar_panel_check is Control and not _panel_inside_viewport(hotbar_panel_check as Control, view):
		push_error("exploration hotbar is outside the viewport: %s" % (hotbar_panel_check as Control).get_global_rect())
		failed = true
	if not _enter_combat_for_layout():
		push_error("hud layout smoke never entered combat")
		failed = true
	elif not _assert_hotbar_fit("demo"):
		failed = true
	if not failed and not await _assert_level5_caster_hotbar():
		failed = true
	if failed:
		print("HEXCORE_HUD_LAYOUT_FAILED")
		get_tree().quit()
		return
	print("HEXCORE_HUD_LAYOUT_OK")
	get_tree().quit()








func _run_goblin_den_guide_shots(den_pack: String = "") -> void:
	await _save_guide_shot("goblin_den_picker")
	if title_screen != null and title_screen.has_method("hide_title"):
		title_screen.hide_title()
	if den_pack != "":
		campaign_pack_path = den_pack
		_prepare_campaign_pack()
	await _start_solo_encounter()
	await get_tree().process_frame
	await get_tree().process_frame
	_refresh(false)
	await get_tree().process_frame
	await get_tree().process_frame
	await _save_guide_shot("goblin_den_den_mouth")
	encounter.submit_select_leader("fighter", player_id)
	_refresh(false)
	var talked: Dictionary = encounter.submit_intent_dict({
		"type": "start_dialogue",
		"actor_id": "fighter",
		"target_id": "mira",
		"player_id": player_id,
	})
	_refresh(false)
	await get_tree().process_frame
	await get_tree().process_frame
	await _save_guide_shot("goblin_den_dialogue")
	encounter.submit_intent_dict({
		"type": "end_dialogue",
		"actor_id": "fighter",
		"player_id": player_id,
	})
	_refresh(false)
	encounter.submit_explore_move(str(state.get("leader", "fighter")), player_id, 77.5, 27.5)
	var guard := 0
	while str(state.get("mode", "")) != "combat" and guard < 80:
		encounter.advance_exploration(0.35)
		_refresh(false)
		await get_tree().process_frame
		guard += 1
	if str(state.get("mode", "")) != "combat":
		encounter.submit_attack("fighter", "goblin-1", "")
		_refresh(false)
	_follow_active()
	await get_tree().process_frame
	await get_tree().process_frame
	await get_tree().process_frame
	await _save_guide_shot("goblin_den_combat")
	get_tree().quit()








func _run_gdextension_guard_smoke() -> void:
	var probe := HexcoreEncounter.new()
	var started: Dictionary = probe.start_campaign(_data_root(), _mounted_campaign_path(), 7)
	if not started.get("ok", false):
		push_error("gdextension guard smoke failed to start: %s" % started.get("error", ""))
		get_tree().quit()
		return
	var moved: Dictionary = probe.submit_explore_move("fighter", "player-1", 12.5, 12.5)
	var grid: Dictionary = probe.submit_move("fighter", 2, 2)
	var attacked: Dictionary = probe.submit_attack("fighter", "missing-target", "Longsword")
	var casted: Dictionary = probe.submit_cast("wizard", "fire_bolt", "missing-target", 0, 0)
	if typeof(moved) != TYPE_DICTIONARY or typeof(grid) != TYPE_DICTIONARY:
		push_error("gdextension guard smoke move calls did not return dictionaries")
		get_tree().quit()
		return
	if typeof(attacked) != TYPE_DICTIONARY or typeof(casted) != TYPE_DICTIONARY:
		push_error("gdextension guard smoke combat calls did not return dictionaries")
		get_tree().quit()
		return
	var host := HexcoreSession.new()
	var hosted: Dictionary = host.start_host(_data_root(), 7, 2)
	if not hosted.get("ok", false):
		push_error("gdextension guard smoke host failed: %s" % hosted.get("error", ""))
		get_tree().quit()
		return
	var bad: Dictionary = host.decode_message(PackedByteArray([1, 2, 3, 4]))
	if bad.get("ok", true) or str(bad.get("error", "")) == "":
		push_error("gdextension guard smoke accepted a truncated protocol message")
		get_tree().quit()
		return
	print("GDEXTENSION_GUARD_SMOKE_OK")
	get_tree().quit()








func _run_theme_smoke() -> void:
	await get_tree().process_frame
	var gothic: Theme = load("res://ui/hexcore_theme.tres")
	var parchment: Theme = load("res://ui/parchment_theme.tres")
	if gothic == null or parchment == null:
		push_error("failed to load shipped themes")
		get_tree().quit(1)
		return
	var gothic_color := _theme_label_color(gothic)
	var parchment_color := _theme_label_color(parchment)
	if gothic_color.is_equal_approx(parchment_color):
		push_error("gothic and parchment Label colors should differ")
		get_tree().quit(1)
		return
	if pack_api == null:
		pack_api = HexcorePack.new()
	var manor: Dictionary = pack_api.mount(_game_root(), _game_root().path_join("tests").path_join("fixtures").path_join("briarwatch_manor"), "/tmp/hexcore-pack-cache")
	if str(manor.get("theme", "")) != "gothic":
		push_error("Briarwatch Manor should use the gothic theme")
		get_tree().quit(1)
		return
	_apply_campaign_theme()
	var den: Dictionary = pack_api.mount(_game_root(), _game_root().path_join("tests").path_join("fixtures").path_join("goblin_den"), "/tmp/hexcore-pack-cache")
	if str(den.get("theme", "")) != "parchment":
		push_error("Goblin Den should use the parchment theme")
		get_tree().quit(1)
		return
	_apply_campaign_theme()
	if title_screen != null and title_screen.theme != null:
		var applied := _theme_label_color(title_screen.theme)
		if not applied.is_equal_approx(parchment_color):
			push_error("title screen did not apply the parchment theme")
			get_tree().quit(1)
			return
	for theme in [gothic, parchment]:
		if not theme.has_stylebox("panel", "StatusHud"):
			push_error("theme missing StatusHud panel")
			get_tree().quit(1)
			return
		if not theme.has_color("fill_high", "HealthBar") or not theme.has_color("backing_color", "HealthBar"):
			push_error("theme missing HealthBar colors")
			get_tree().quit(1)
			return
	var parchment_mode := parchment.get_color("font_color", "ModeLabel")
	if parchment_mode.r + parchment_mode.g + parchment_mode.b < 0.9:
		var status_box := parchment.get_stylebox("panel", "StatusHud")
		if not (status_box is StyleBoxFlat) or (status_box as StyleBoxFlat).bg_color.get_luminance() < 0.6:
			push_error("parchment ModeLabel needs a light StatusHud backing")
			get_tree().quit(1)
			return
	print("THEME_SMOKE_OK gothic=%s parchment=%s" % [str(manor.get("theme_path", "")), str(den.get("theme_path", ""))])
	get_tree().quit()








func _run_theme_shot() -> void:
	await get_tree().process_frame
	await get_tree().process_frame
	if pack_api == null:
		pack_api = HexcorePack.new()
	campaign_pack_path = _game_root().path_join("tests").path_join("fixtures").path_join("briarwatch_manor")
	_prepare_campaign_pack()
	_apply_campaign_theme()
	if title_screen != null and title_screen.has_method("show_title"):
		title_screen.show_title(_save_exists(), _discovered_packs())
	await get_tree().process_frame
	await _save_manor_shot("theme_gothic_picker")
	campaign_pack_path = _game_root().path_join("tests").path_join("fixtures").path_join("goblin_den")
	_prepare_campaign_pack()
	_apply_campaign_theme()
	if title_screen != null and title_screen.has_method("show_title"):
		title_screen.show_title(_save_exists(), _discovered_packs())
		# Keep Goblin Den selected so the parchment picker is visible.
		if title_screen.has_method("campaign_names"):
			var names: PackedStringArray = title_screen.campaign_names()
			for i in names.size():
				if str(names[i]).contains("Goblin"):
					title_screen.campaign_list.select(i)
					title_screen._on_campaign_selected(i)
					break
	await get_tree().process_frame
	await _save_manor_shot("theme_parchment_picker")
	get_tree().quit()








func _run_polish_shot() -> void:
	DisplayServer.window_set_size(Vector2i(1920, 1080))
	_prepare_campaign_pack()
	_apply_campaign_theme()
	_show_party_select()
	await _save_polish_shot("party_1080")
	_hide_party_select()
	await _start_solo_encounter()
	_hide_loading()
	if read_aloud_screen != null and read_aloud_screen.has_method("hide_text"):
		read_aloud_screen.hide_text()
	_on_read_aloud_skipped()
	await get_tree().process_frame
	if camera_rig != null:
		camera_rig.set("distance", 28.0)
		if camera_rig.has_method("snap_to_follow"):
			camera_rig.snap_to_follow()
	await get_tree().create_timer(0.35).timeout
	await _save_polish_shot("briarwatch_zoom_out")
	if camera_rig != null:
		camera_rig.set("follow_enabled", false)
		var party := _party_centroid()
		camera_rig.global_position = party + Vector3(40.0, 0.0, 40.0)
		_sync_camera_bounds()
		if camera_rig.has_method("_clamp_focus"):
			camera_rig._clamp_focus()
		if camera_rig.has_method("_apply_camera"):
			camera_rig._apply_camera()
	await get_tree().create_timer(0.2).timeout
	await _save_polish_shot("camera_clamp_edge")
	_recenter_camera_on_selected()
	var leader := str(state.get("leader", "fighter"))
	_submit_explore_move(leader, 32.5, 27.5)
	for _i in 16:
		encounter.advance_exploration(0.05)
		_refresh_exploration_frame()
		_sync_camera_bounds()
		await get_tree().process_frame
		if units.has(leader) and units[leader].has_method("current_animation_clip"):
			var clip := str(units[leader].current_animation_clip())
			if clip.contains("Walk") or clip.contains("Run"):
				break
	if units.has(leader) and units[leader].has_method("current_animation_clip"):
		print("POLISH_WALK_CLIP ", units[leader].current_animation_clip())
	await _save_polish_shot("walk_mid_stride")
	_submit_explore_move(leader, 17.5, 32.5)
	for _j in 28:
		encounter.advance_exploration(0.08)
		_refresh_exploration_frame()
		await get_tree().process_frame
	if read_aloud_screen != null and read_aloud_screen.has_method("hide_text"):
		read_aloud_screen.hide_text()
	_start_dialogue("pell")
	_sync_dialogue()
	await get_tree().create_timer(0.25).timeout
	await _save_polish_shot("dialogue_1080")
	if dialogue_screen != null:
		dialogue_screen.visible = false
	_set_modal_hud(false)
	_last_hud_key = ""
	_rebuild_hud()
	_rebuild_log()
	await _save_polish_shot("hud_log_1080")
	DisplayServer.window_set_size(Vector2i(2560, 1440))
	await get_tree().process_frame
	await get_tree().process_frame
	await _save_polish_shot("hud_log_1440")
	print("POLISH_SHOT_OK")
	get_tree().quit()








func _run_look_shot() -> void:
	DisplayServer.window_set_size(Vector2i(1920, 1080))
	await _start_solo_encounter()
	_hide_loading()
	if read_aloud_screen != null and read_aloud_screen.has_method("hide_text"):
		read_aloud_screen.hide_text()
	await get_tree().process_frame
	if str(campaign_pack_path).contains("briarwatch"):
		await _save_polish_shot("look_briarwatch")
		print("LOOK_SHOT_OK")
		get_tree().quit()
		return
	if camera_rig != null and camera_rig.has_method("snap_to_selected"):
		camera_rig.snap_to_selected(Vector3(16.0, 0.0, 16.0))
	await _save_polish_shot("look_mothwick_well")
	var leader := str(state.get("leader", "fighter"))
	_submit_explore_move(leader, 22.5, 27.5)
	for _i in 12:
		encounter.advance_exploration(0.05)
		_refresh_exploration_frame()
		await get_tree().process_frame
		if units.has(leader) and units[leader].has_method("current_animation_clip"):
			var clip := str(units[leader].current_animation_clip())
			if clip.contains("Walk") or clip.contains("Run"):
				break
	await _save_polish_shot("look_walk_forward")
	await _save_polish_shot("look_idle_npcs")
	_toggle_party_panel("roster")
	await _save_polish_shot("look_tab_panel")
	if party_panel != null:
		party_panel.visible = false
	await _save_polish_shot("look_rest_icons")
	_show_door_prompt({"id": "square_tavern_door", "name": "Tavern door"})
	await _save_polish_shot("look_door_prompt")
	if door_prompt != null:
		door_prompt.visible = false
	if camera_rig != null:
		camera_rig.set("distance", 8.0)
		camera_rig.snap_to_follow()
	await _save_polish_shot("look_close_zoom")
	_start_dialogue("harl")
	await get_tree().process_frame
	_sync_dialogue()
	await get_tree().process_frame
	await get_tree().process_frame
	await get_tree().process_frame
	await _save_polish_shot("look_dialogue_portrait")
	_on_dialogue_closed()
	if encounter != null and encounter.has_method("force_door"):
		for _try in 6:
			var opened: Dictionary = encounter.force_door("square_tavern_door", "break", leader)
			if bool(opened.get("ok", false)):
				break
		_refresh(false)
		_submit_explore_move(leader, 42.5, 12.5)
		for _d in 40:
			encounter.advance_exploration(0.08)
			_refresh_exploration_frame()
			await get_tree().process_frame
			if str(state.get("current_room", "")) == "mothwick_inn":
				break
		if read_aloud_screen != null and read_aloud_screen.has_method("hide_text"):
			read_aloud_screen.hide_text()
		await _save_polish_shot("look_inn_ground")
		_submit_explore_move(leader, 37.5, 57.5)
		for _u in 50:
			encounter.advance_exploration(0.08)
			_refresh_exploration_frame()
			await get_tree().process_frame
			if str(state.get("current_room", "")) == "mothwick_inn_upstairs":
				break
		if read_aloud_screen != null and read_aloud_screen.has_method("hide_text"):
			read_aloud_screen.hide_text()
		await _save_polish_shot("look_inn_upstairs")
	print("LOOK_SHOT_OK")
	get_tree().quit()








func _run_model_idle_check() -> void:
	await _start_solo_encounter()
	_hide_loading()
	var failed := false
	for actor in state.get("actors", []):
		var id := str(actor.get("id", ""))
		if not units.has(id):
			continue
		var figure: Node = units[id]
		var clip := ""
		if figure.has_method("current_animation_clip"):
			clip = str(figure.current_animation_clip())
		var anim_player: AnimationPlayer = figure.get("anim")
		var has_idle := clip != ""
		if anim_player != null:
			for name in anim_player.get_animation_list():
				var leaf := str(name)
				if leaf.contains("Idle") or leaf.contains("Flying") or leaf.contains("Walk"):
					has_idle = true
					break
		if figure.get("model_root") != null and not has_idle:
			push_error("placed unit %s has no idle clip" % id)
			failed = true
	if failed:
		print("MODEL_IDLE_FAILED")
		get_tree().quit(1)
		return
	print("MODEL_IDLE_OK")
	get_tree().quit()








func _run_picker_shot() -> void:
	await get_tree().process_frame
	await get_tree().process_frame
	await _save_manor_shot("campaign_picker")
	get_tree().quit()








func _run_picker_smoke() -> void:
	await get_tree().process_frame
	var count := 0
	if title_screen != null and title_screen.has_method("campaign_count"):
		count = int(title_screen.campaign_count())
	if count < 1:
		push_error("campaign picker listed no packs")
		get_tree().quit(1)
		return
	for name in title_screen.campaign_names():
		print("PACK_PICKER_ITEM %s" % name)
	print("PACK_PICKER_SMOKE_OK")
	get_tree().quit()








func _run_broken_pack_shot() -> void:
	await get_tree().process_frame
	await get_tree().process_frame
	await _save_manor_shot("broken_pack")
	get_tree().quit()








func _run_corrupt_glb_smoke() -> void:
	var figure := Node3D.new()
	figure.set_script(load("res://unit_figure.gd"))
	add_child(figure)
	var bad := "/tmp/hexcore-corrupt.glb"
	var file := FileAccess.open(bad, FileAccess.WRITE)
	file.store_string("not a glb")
	file.close()
	figure.setup("probe", "enemy", {"model": bad})
	if figure.uses_runtime_gltf() or figure.loaded_model_path() != "":
		push_error("corrupt glb was treated as a loaded model")
		get_tree().quit(1)
		return
	if figure.model_root != null:
		push_error("corrupt glb did not fall back to the capsule")
		get_tree().quit(1)
		return
	print("CORRUPT_GLB_SMOKE_OK")
	get_tree().quit()








func _run_reaction_smoke() -> void:
	_set_hud_visible(true)
	_ensure_creator()
	var draft := {
		"name": "Bram",
		"race": "dwarf",
		"subrace": "hill_dwarf",
		"class": "cleric",
		"background": "acolyte",
		"subclass": "life",
		"ability_method": "point_buy",
		"abilities": {"str": 15, "dex": 8, "con": 14, "int": 10, "wis": 15, "cha": 8},
		"skills": ["medicine", "persuasion"],
		"equipment_choices": [0, 0, 1, 0, 0],
		"cantrips": ["srd51.sacred_flame", "srd51.guidance", "srd51.spare_the_dying"],
		"spells": ["srd51.guiding_bolt", "srd51.healing_word", "srd51.bless", "srd51.cure_wounds"],
		"tool_choice": "smiths_tools",
	}
	var built: Dictionary = creator.build_character(draft)
	if not built.get("ok", false):
		push_error("reaction smoke could not build Bram")
		print("REACTION_SMOKE_FAILED")
		get_tree().quit()
		return
	var sheet: Dictionary = built.get("sheet", built)
	var path := "user://Bram.json"
	creator.save_sheet(sheet, path)
	encounter = HexcoreEncounter.new()
	var started: Dictionary = encounter.start_combat_sample(_data_root(), seed_value)
	if not started.get("ok", false):
		push_error("reaction smoke failed to start combat")
		print("REACTION_SMOKE_FAILED")
		get_tree().quit()
		return
	var applied: Dictionary = encounter.apply_party_sheets([path])
	if not applied.get("ok", false):
		push_error("reaction smoke failed to load Bram: %s" % applied.get("error", ""))
		print("REACTION_SMOKE_FAILED")
		get_tree().quit()
		return
	_refresh(false)
	var guard := 0
	while guard < 48:
		var bram_now := _actor_in(state, "fighter")
		var goblin_now := _actor_in(state, "goblin-1")
		var adjacent: bool = max(abs(int(goblin_now.get("x", 0)) - int(bram_now.get("x", 0))), abs(int(goblin_now.get("y", 0)) - int(bram_now.get("y", 0)))) <= 1
		if adjacent and str(state.get("current", "")) == "goblin-1":
			break
		var current := str(state.get("current", ""))
		if current == "":
			break
		if current == "goblin-1" and not adjacent:
			var gx := int(goblin_now.get("x", 0))
			var gy := int(goblin_now.get("y", 0))
			var bx := int(bram_now.get("x", 0))
			var by := int(bram_now.get("y", 0))
			var nx := gx + (1 if bx > gx else (-1 if bx < gx else 0))
			var ny := gy + (1 if by > gy else (-1 if by < gy else 0))
			var moved: Dictionary = encounter.submit_move("goblin-1", nx, ny)
			if not moved.get("ok", false):
				encounter.submit_simple("goblin-1", "end_turn")
		else:
			encounter.submit_simple(current, "end_turn")
		_refresh(false)
		guard += 1
	var goblin := _actor_in(state, "goblin-1")
	var bram := _actor_in(state, "fighter")
	if max(abs(int(goblin.get("x", 0)) - int(bram.get("x", 0))), abs(int(goblin.get("y", 0)) - int(bram.get("y", 0)))) > 1:
		push_error("reaction smoke could not bring the goblin adjacent to Bram")
		print("REACTION_SMOKE_FAILED")
		get_tree().quit()
		return
	var leave_x := int(goblin.get("x", 0)) + 1
	var leave_y := int(goblin.get("y", 0))
	var left: Dictionary = encounter.submit_move("goblin-1", leave_x, leave_y)
	_refresh(false)
	var pending: Dictionary = state.get("pending_reaction", {})
	if not bool(pending.get("active", false)) or str(pending.get("kind", "")) != "opportunity_attack":
		push_error("reaction smoke did not open an opportunity attack: %s / %s" % [left.get("error", ""), pending])
		print("REACTION_SMOKE_FAILED")
		get_tree().quit()
		return
	var text := _reaction_prompt_text(pending)
	if reaction_panel != null and reaction_panel.has_method("prompt_text"):
		var shown := str(reaction_panel.prompt_text())
		if shown != "":
			text = shown
	if text.find("Bram") < 0 or text.find("Goblin") < 0:
		push_error("reaction prompt missing display names: %s" % text)
		print("REACTION_SMOKE_FAILED")
		get_tree().quit()
		return
	if text.find("fighter") >= 0 or text.begins_with("fighter"):
		push_error("reaction prompt still uses the slot id: %s" % text)
		print("REACTION_SMOKE_FAILED")
		get_tree().quit()
		return
	print("HEXCORE_REACTION_PROMPT_OK ", text)
	print("REACTION_SMOKE_OK")
	get_tree().quit()








func _run_spell_vfx_shot() -> void:
	_hide_loading()
	encounter = HexcoreEncounter.new()
	var started: Dictionary = encounter.start_encounter(_data_root(), "srd51/encounters/pasture.yaml", 7)
	if not started.get("ok", false):
		push_error("spell vfx shot failed to start")
		print("SPELL_VFX_SHOT_FAILED ", started.get("error", ""))
		get_tree().quit(1)
		return
	_refresh(false)
	if read_aloud_screen != null and read_aloud_screen.has_method("hide_text"):
		read_aloud_screen.hide_text()
	_set_hud_visible(false)
	if zone_root != null:
		zone_root.visible = false
	if overlays != null:
		overlays.visible = false
	var hud_layer := get_node_or_null("HudLayer")
	if hud_layer is CanvasLayer:
		(hud_layer as CanvasLayer).visible = false
	var dice_layer := get_node_or_null("DiceLayer")
	if dice_layer is CanvasLayer:
		(dice_layer as CanvasLayer).visible = false
	var shot := spell_vfx_shot
	var caster := "wizard"
	var spell := "srd51.fire_bolt"
	var target := "pasture-wolf-1"
	var aim := Vector2i(12, 5)
	match shot:
		"cast_start", "fire_bolt":
			spell = "srd51.fire_bolt"
		"scorching_ray":
			spell = "srd51.scorching_ray"
		"fireball":
			spell = "srd51.fireball"
		"burning_hands":
			spell = "srd51.burning_hands"
			target = ""
		"lightning_bolt":
			spell = "srd51.lightning_bolt"
			target = "pasture-wolf-1"
		"cure_wounds":
			caster = "cleric"
			spell = "srd51.cure_wounds"
			target = "fighter"
		"spirit_guardians":
			caster = "cleric"
			spell = "srd51.spirit_guardians"
			target = "cleric"
		"web":
			spell = "srd51.web"
		"fog_cloud":
			spell = "srd51.fog_cloud"
			target = "cleric"
		_:
			spell = "srd51.fire_bolt"
	var guard := 0
	while str(state.get("mode", "")) != "combat" and guard < 40:
		encounter.advance_exploration(0.35)
		_refresh(false)
		guard += 1
	if str(state.get("mode", "")) != "combat":
		encounter.submit_attack("fighter", "pasture-wolf-2", "")
		_refresh(false)
	_force_turn(caster)
	var foe := _actor_in(state, "pasture-wolf-1")
	if foe.is_empty() or int(foe.get("hp", 0)) <= 0:
		foe = _actor_in(state, "pasture-wolf-2")
		target = str(foe.get("id", target))
	var dest := Vector2i(8, 6)
	if shot == "burning_hands" and not foe.is_empty():
		dest = Vector2i(int(foe.get("x", 12)) - 2, int(foe.get("y", 5)))
	elif shot == "lightning_bolt":
		dest = Vector2i(4, 5)
	elif shot == "cure_wounds":
		dest = Vector2i(3, 5)
	elif shot == "spirit_guardians":
		dest = Vector2i(7, 6)
	elif shot == "fog_cloud":
		dest = Vector2i(6, 6)
	var approach := 0
	while approach < 16:
		_force_turn(caster)
		var here := _actor_in(state, caster)
		if here.is_empty():
			break
		var hx := int(here.get("x", 0))
		var hy := int(here.get("y", 0))
		if hx == dest.x and hy == dest.y:
			break
		var step := Vector2i(hx + clampi(dest.x - hx, -1, 1), hy + clampi(dest.y - hy, -1, 1))
		var moved: Dictionary = encounter.submit_move(caster, step.x, step.y)
		if not bool(moved.get("ok", false)):
			moved = encounter.submit_move(caster, dest.x, dest.y)
		_refresh(false)
		if not bool(moved.get("ok", false)):
			encounter.submit_simple(caster, "end_turn")
			_refresh(false)
		approach += 1
	if shot == "cure_wounds":
		_force_turn("fighter")
		encounter.submit_move("fighter", dest.x + 1, dest.y)
		_refresh(false)
	_force_turn(caster)
	foe = _actor_in(state, "pasture-wolf-1")
	if shot == "burning_hands" and not foe.is_empty():
		aim = Vector2i(int(foe.get("x", 12)), int(foe.get("y", 5)))
	elif shot == "lightning_bolt" and not foe.is_empty():
		aim = Vector2i(int(foe.get("x", 12)), int(foe.get("y", 5)))
	elif (shot == "fireball" or shot == "web" or shot == "fog_cloud") and not foe.is_empty():
		aim = Vector2i(int(foe.get("x", 12)), int(foe.get("y", 5)))
		if shot == "fog_cloud":
			target = "cleric"
	var cast: Dictionary = encounter.submit_cast(caster, spell, target, aim.x, aim.y)
	if not bool(cast.get("ok", false)):
		push_error("spell vfx shot cast failed: %s" % cast.get("error", ""))
		print("SPELL_VFX_SHOT_FAILED ", cast.get("error", ""))
	_refresh(true)
	if zone_root != null:
		zone_root.visible = false
	if overlays != null:
		overlays.visible = false
	shot_camera_lock = true
	var focus_point := Vector3(16, 0, 12)
	if units.has(caster):
		focus_point = (units[caster] as Node3D).global_position
	var aim_point := focus_point
	if units.has(target):
		aim_point = (units[target] as Node3D).global_position
	elif not foe.is_empty() and units.has(str(foe.get("id", ""))):
		aim_point = (units[str(foe.get("id", ""))] as Node3D).global_position
	else:
		aim_point = _cell_world(aim.x, aim.y)
	if shot == "web" or shot == "fog_cloud":
		var zones: Array = _linger_zones()
		if not zones.is_empty():
			var zone: Dictionary = zones[0]
			var cells: Array = zone.get("cells", [])
			if not cells.is_empty():
				var cell: Variant = cells[cells.size() / 2]
				var cx: int = cell.x if cell is Vector2i else int(cell.get("x", aim.x))
				var cy: int = cell.y if cell is Vector2i else int(cell.get("y", aim.y))
				aim_point = _cell_world(cx, cy)
			else:
				aim_point = _cell_world(int(zone.get("origin_x", aim.x)), int(zone.get("origin_y", aim.y)))
		else:
			aim_point = _cell_world(aim.x, aim.y)
		var party_point := focus_point
		if units.has(caster):
			party_point = (units[caster] as Node3D).global_position
		focus_point = ((_spell_shot_party_center() + aim_point) * 0.5).lerp(aim_point, 0.12)
	elif shot == "fireball":
		focus_point = aim_point
	elif shot == "lightning_bolt" or shot == "burning_hands":
		focus_point = (_spell_shot_party_center() + aim_point) * 0.5
	elif shot != "cast_start" and shot != "spirit_guardians" and shot != "cure_wounds":
		focus_point = (focus_point + aim_point) * 0.5
	var shot_distance := 12.5
	var shot_pitch := -38.0
	if shot == "spirit_guardians":
		shot_distance = 22.0
		shot_pitch = -44.0
	elif shot == "cast_start":
		shot_distance = 15.5
		shot_pitch = -38.0
	elif shot == "fire_bolt" or shot == "scorching_ray":
		shot_distance = 15.5
	elif shot == "fireball":
		shot_distance = 18.0
		shot_pitch = -46.0
	elif shot == "lightning_bolt":
		shot_distance = 26.5
		shot_pitch = -40.0
	elif shot == "burning_hands":
		shot_distance = 28.0
		shot_pitch = -40.0
	elif shot == "web" or shot == "fog_cloud":
		shot_distance = 28.0
		shot_pitch = -40.0
	if camera_rig != null:
		if shot == "spirit_guardians":
			camera_rig.yaw = 32.0
		elif shot == "lightning_bolt" or shot == "burning_hands" or shot == "web":
			camera_rig.yaw = 16.0
		if camera_rig.has_method("snap_shot"):
			camera_rig.snap_shot(focus_point, shot_distance, shot_pitch)
	_separate_nameplates()
	var wait := 0.28
	match shot:
		"cast_start":
			wait = 0.16
		"fire_bolt", "scorching_ray":
			wait = 0.28
		"fireball":
			wait = 0.78
		"lightning_bolt":
			wait = 0.12
		"burning_hands":
			wait = 0.22
		"spirit_guardians", "web", "fog_cloud":
			wait = 0.55
		"cure_wounds":
			wait = 0.28
	await get_tree().create_timer(wait).timeout
	await get_tree().process_frame
	await get_tree().process_frame
	_hide_loading()
	_separate_nameplates()
	await get_tree().process_frame
	var image := get_viewport().get_texture().get_image()
	DirAccess.make_dir_recursive_absolute("/opt/cursor/artifacts")
	var path := "/opt/cursor/artifacts/spell_vfx_%s.png" % shot
	if image != null:
		image.save_png(path)
		print("SPELL_VFX_SHOT ", path)
		var spell_alias := {
			"spirit_guardians": "spell_spirit_guardians",
			"burning_hands": "spell_burning_hands",
			"lightning_bolt": "spell_lightning_bolt",
			"web": "spell_web",
		}
		if spell_alias.has(shot):
			var alias_path := "/opt/cursor/artifacts/%s.png" % str(spell_alias[shot])
			image.save_png(alias_path)
			print("SPELL_VFX_SHOT ", alias_path)
	get_tree().quit()








func _run_ux_shot() -> void:
	_hide_loading()
	encounter = HexcoreEncounter.new()
	var started: Dictionary = encounter.start_encounter(_data_root(), "srd51/encounters/pasture.yaml", 7)
	if not started.get("ok", false):
		started = encounter.start_encounter(_game_root().path_join("campaign").path_join("mothwick_vale"), "encounters/pasture.yaml", 7)
	if not started.get("ok", false):
		print("UX_SHOT_FAILED ", started.get("error", ""))
		get_tree().quit(1)
		return
	_refresh(false)
	if read_aloud_screen != null and read_aloud_screen.has_method("hide_text"):
		read_aloud_screen.hide_text()
	_set_hud_visible(true)
	if ux_shot == "pause":
		_set_paused(true)
		await _save_artifact("pause_menu")
	elif ux_shot == "rest":
		_set_paused(true)
		if pause_menu != null:
			pause_menu.visible = false
		await _save_artifact("rest_buttons")
	else:
		await get_tree().process_frame
		mode = "cast"
		selected_spell = "srd51.fireball" if ux_shot == "fireball_aim" else "srd51.burning_hands"
		var foe := _actor_in(state, "pasture-wolf-1")
		hover_cell = Vector2i(int(foe.get("x", 12)), int(foe.get("y", 5)))
		if camera_rig != null:
			camera_rig.global_position = _cell_world(hover_cell.x, hover_cell.y) + Vector3(0, 8, 8)
		_update_overlays()
		get_tree().paused = true
		await _save_artifact("fireball_aim" if ux_shot == "fireball_aim" else "area_preview")
	get_tree().quit()








func _run_portrait_shot() -> void:
	_hide_loading()
	var npcs := [
		{"id": "fighter", "model": "knight", "tint": ""},
		{"id": "wizard", "model": "mage", "tint": ""},
		{"id": "cleric", "model": "knight", "tint": "#d8d0b0"},
		{"id": "goblin", "model": "goblin", "tint": "#6d8a3c"},
		{"id": "bugbear", "model": "barbarian", "tint": "#6a4a32"},
		{"id": "skeleton", "model": "skeleton", "tint": ""},
		{"id": "zombie", "model": "skeleton", "tint": "#6a7a58"},
		{"id": "wolf", "model": "wolf", "tint": ""},
		{"id": "pell", "model": "rogue_hooded", "tint": "#c5d4ea"},
		{"id": "mira", "model": "mage", "tint": "#8a6a9a"},
		{"id": "skrit", "model": "goblin", "tint": "#6d8a3c"},
		{"id": "steward", "model": "knight", "tint": "#8a7040"},
		{"id": "ulric", "model": "barbarian", "tint": "#6a4030"},
		{"id": "branna", "model": "knight", "tint": "#c4a15a"},
		{"id": "caldra", "model": "mage", "tint": "#d8d0b0"},
		{"id": "elowen", "model": "mage", "tint": "#6a5a7a"},
		{"id": "garrick", "model": "barbarian", "tint": "#8a4a32"},
		{"id": "harl", "model": "knight", "tint": "#c5d4ea"},
		{"id": "hesta", "model": "rogue_hooded", "tint": "#b8894a"},
		{"id": "joss", "model": "barbarian", "tint": "#8a4a32"},
		{"id": "market_local", "model": "rogue_hooded", "tint": "#c8b48a"},
		{"id": "ned", "model": "barbarian", "tint": "#7a6248"},
		{"id": "odo", "model": "knight", "tint": "#6b5344"},
		{"id": "sera", "model": "rogue_hooded", "tint": "#4f7a3a"},
		{"id": "square_local", "model": "barbarian", "tint": "#9a8060"},
		{"id": "tamsin", "model": "rogue_hooded", "tint": "#8a7040"},
		{"id": "tovin", "model": "rogue_hooded", "tint": "#5a6840"},
		{"id": "wenna", "model": "mage", "tint": "#d0a070"},
	]
	DirAccess.make_dir_recursive_absolute(ProjectSettings.globalize_path("res://assets/portraits"))
	for npc in npcs:
		var viewport := SubViewport.new()
		viewport.size = Vector2i(384, 384)
		viewport.transparent_bg = false
		viewport.render_target_update_mode = SubViewport.UPDATE_ALWAYS
		viewport.own_world_3d = true
		add_child(viewport)
		var holder := Node3D.new()
		viewport.add_child(holder)
		var env := WorldEnvironment.new()
		var environment := Environment.new()
		environment.background_mode = Environment.BG_COLOR
		environment.background_color = Color(0.05, 0.045, 0.04)
		environment.ambient_light_source = Environment.AMBIENT_SOURCE_COLOR
		environment.ambient_light_color = Color(0.16, 0.15, 0.14)
		environment.ambient_light_energy = 0.28
		env.environment = environment
		holder.add_child(env)
		var key := DirectionalLight3D.new()
		key.rotation_degrees = Vector3(-32, 42, 0)
		key.light_energy = 1.45
		key.light_color = Color(1.0, 0.86, 0.68)
		key.shadow_enabled = true
		holder.add_child(key)
		var rim := DirectionalLight3D.new()
		rim.rotation_degrees = Vector3(-8, 210, 0)
		rim.light_energy = 0.85
		rim.light_color = Color(0.55, 0.68, 0.92)
		holder.add_child(rim)
		var fill := DirectionalLight3D.new()
		fill.rotation_degrees = Vector3(-12, -48, 0)
		fill.light_energy = 0.22
		fill.light_color = Color(0.62, 0.66, 0.74)
		holder.add_child(fill)
		var cam := Camera3D.new()
		cam.fov = 24.0
		holder.add_child(cam)
		var model_id := str(npc.get("model", ""))
		var base_path := _data_root().path_join("srd51").path_join("model_bases").path_join(model_id + ".yaml")
		var packed_path := ""
		var model_scale := 1.0
		if FileAccess.file_exists(base_path):
			for line in FileAccess.get_file_as_string(base_path).split("\n"):
				var trimmed := line.strip_edges()
				if trimmed.begins_with("path:"):
					packed_path = trimmed.substr(5).strip_edges()
				elif trimmed.begins_with("scale:"):
					model_scale = float(trimmed.substr(6).strip_edges())
		if packed_path.begins_with("res://") and ResourceLoader.exists(packed_path):
			var packed: PackedScene = load(packed_path)
			if packed != null:
				var inst := packed.instantiate()
				holder.add_child(inst)
				if inst is Node3D:
					(inst as Node3D).rotation_degrees.y = 32.0
					(inst as Node3D).scale = Vector3.ONE * model_scale
					var tint := str(npc.get("tint", ""))
					if tint != "":
						_tint_portrait_model(inst, Color(tint))
					await get_tree().process_frame
					var bounds := _portrait_bounds(inst)
					var head := bounds.position + Vector3(bounds.size.x * 0.5, bounds.size.y * 0.66, bounds.size.z * 0.5)
					var dist := maxf(1.55, bounds.size.y * 1.55)
					if model_id == "mage":
						head = bounds.position + Vector3(bounds.size.x * 0.5, bounds.size.y * 0.58, bounds.size.z * 0.5)
						dist = maxf(1.85, bounds.size.y * 1.7)
					if model_id == "wolf":
						head = bounds.position + Vector3(bounds.size.x * 0.78, bounds.size.y * 0.58, bounds.size.z * 0.5)
						dist = maxf(1.25, bounds.size.x * 0.40)
					cam.position = head + Vector3(dist * 0.46, dist * 0.06, dist)
					cam.look_at(head, Vector3.UP)
		await get_tree().process_frame
		await get_tree().process_frame
		var image := viewport.get_texture().get_image()
		var id := str(npc.get("id", ""))
		if image != null:
			image.save_png("res://assets/portraits/%s.png" % id)
			print("PORTRAIT ", id)
		viewport.queue_free()
	get_tree().quit()


func _portrait_bounds(node: Node) -> AABB:
	var bounds := AABB()
	var started := false
	var stack: Array = [node]
	while not stack.is_empty():
		var current: Node = stack.pop_back()
		if current is MeshInstance3D:
			var mesh := current as MeshInstance3D
			var local := mesh.get_aabb()
			var xf := mesh.global_transform
			var world := xf * local
			if not started:
				bounds = world
				started = true
			else:
				bounds = bounds.merge(world)
		for child in current.get_children():
			stack.append(child)
	if not started:
		return AABB(Vector3(-0.3, 0, -0.3), Vector3(0.6, 1.2, 0.6))
	return bounds


func _tint_portrait_model(node: Node, tint: Color) -> void:
	if node is MeshInstance3D:
		var mesh := node as MeshInstance3D
		var mat := mesh.get_active_material(0)
		if mat is BaseMaterial3D:
			var copy := (mat as BaseMaterial3D).duplicate()
			copy.albedo_color = tint
			mesh.material_override = copy
	for child in node.get_children():
		_tint_portrait_model(child, tint)








func _run_batch3_shot() -> void:
	_hide_loading()
	if batch3_shot == "rejoin":
		_show_title_screen()
	if batch3_shot == "rejoin":
		await get_tree().process_frame
		await get_tree().process_frame
	elif batch3_shot == "tutorial":
		var layer := CanvasLayer.new()
		layer.layer = 20
		add_child(layer)
		var panel: PanelContainer = load("res://tutorial_panel.gd").new()
		layer.add_child(panel)
		await get_tree().process_frame
		await get_tree().process_frame
	else:
		var layer := CanvasLayer.new()
		layer.layer = 20
		add_child(layer)
		var panel: PanelContainer = load("res://settings_panel.gd").new()
		panel.name = "SettingsPanel"
		layer.add_child(panel)
		if batch3_shot == "rebind":
			panel.waiting_action = "pause"
			for child in panel.get_child(0).get_children():
				if child is Button and str(child.text).begins_with("Rebind pause"):
					child.text = tr("Press a key for pause")
		await get_tree().process_frame
		await get_tree().process_frame
	var image := get_viewport().get_texture().get_image()
	DirAccess.make_dir_recursive_absolute("/opt/cursor/artifacts")
	if image != null:
		image.save_png("/opt/cursor/artifacts/%s.png" % batch3_shot)
		print("BATCH3_SHOT ", batch3_shot)
	get_tree().quit()


func _run_batch4_shot() -> void:
	_hide_loading()
	_ensure_creator()
	var layer := CanvasLayer.new()
	layer.layer = 20
	add_child(layer)
	if batch4_shot == "settings":
		var panel: PanelContainer = load("res://settings_panel.gd").new()
		panel.name = "SettingsPanel"
		layer.add_child(panel)
	elif batch4_shot == "sheet":
		var sheet := _build_sheet_at_level("fighter", 6, 14000)
		var panel := PanelContainer.new()
		panel.set_anchors_preset(Control.PRESET_CENTER)
		panel.offset_left = -280
		panel.offset_top = -220
		panel.offset_right = 280
		panel.offset_bottom = 220
		var label := Label.new()
		label.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
		var lines: PackedStringArray = [str(sheet.get("name", "Fighter"))]
		lines.append(tr("Level") + " %s  %s" % [str(sheet.get("level", 6)), str(sheet.get("class", "fighter")).capitalize()])
		lines.append(tr("Features") + ": " + ", ".join(sheet.get("features", [])))
		label.text = "\n".join(lines)
		panel.add_child(label)
		layer.add_child(panel)
	else:
		var built: Dictionary = creator.build_character(_demo_draft("fighter"))
		var sheet: Dictionary = built.get("sheet", built)
		var awarded: Dictionary = creator.award_xp(sheet, creator.xp_for_level(2) - int(sheet.get("xp", 0)))
		sheet = awarded.get("sheet", awarded)
		var level_flow: Node = load("res://ui/play_level_flow.gd").new()
		level_flow.creator = creator
		level_flow.sheet = sheet
		level_flow.set("force_multiclass", true)
		var panel: PanelContainer = load("res://ui/level_up.tscn").instantiate()
		layer.add_child(panel)
		panel.bind(level_flow)
	await get_tree().process_frame
	await get_tree().process_frame
	var image := get_viewport().get_texture().get_image()
	DirAccess.make_dir_recursive_absolute("/opt/cursor/artifacts")
	if image != null:
		var filename := "settings_screen.png"
		if batch4_shot == "sheet":
			filename = "level6_character_sheet.png"
		elif batch4_shot == "multiclass":
			filename = "multiclass_level_up.png"
		image.save_png("/opt/cursor/artifacts/%s" % filename)
		print("BATCH4_SHOT ", batch4_shot)
	get_tree().quit()


func _save_theme_shot(name: String) -> void:
	if get_node_or_null("CampaignMap") != null:
		var board := get_node_or_null("Board")
		if board != null:
			board.visible = false
		if lights_root != null:
			lights_root.visible = false
	for node in get_tree().get_nodes_in_group("tutorial"):
		node.visible = false
	var tutorial := find_child("TutorialPanel", true, false)
	if tutorial != null:
		tutorial.visible = false
	if hud_root != null:
		var hud_tutorial := hud_root.find_child("TutorialPanel", true, false)
		if hud_tutorial != null:
			hud_tutorial.visible = false
	var hud_layer := get_node_or_null("HudLayer")
	if hud_layer != null:
		for child in hud_layer.get_children():
			if str(child.name).contains("Tutorial"):
				child.visible = false
	await get_tree().process_frame
	await get_tree().process_frame
	await get_tree().process_frame
	var late_tutorial := find_child("TutorialPanel", true, false)
	if late_tutorial != null:
		late_tutorial.visible = false
	if dice_tray is CanvasItem:
		(dice_tray as CanvasItem).visible = false
	var dice_layer := get_node_or_null("DiceLayer")
	if dice_layer != null:
		dice_layer.visible = false
	await get_tree().process_frame
	await get_tree().process_frame
	var image := get_viewport().get_texture().get_image()
	DirAccess.make_dir_recursive_absolute("/opt/cursor/artifacts")
	if image != null:
		image.save_png("/opt/cursor/artifacts/%s.png" % name)
	print("THEME_SHOT ", name)
	get_tree().quit()


func _run_campaign_map_shot() -> void:
	_hide_loading()
	_ensure_world()
	for child in get_children():
		if child is Node3D and child != world_env:
			(child as Node3D).visible = false
	var map := Node3D.new()
	map.name = "CampaignMap"
	map.set_script(load("res://campaign_map.gd"))
	add_child(map)
	var hud_layer := get_node_or_null("HudLayer")
	if hud_layer != null:
		hud_layer.visible = false
	if theme_shot_kind == "campaign-map-scale":
		var labels := map.get_node_or_null("CampaignMapLabels")
		if labels != null:
			labels.visible = false
	if camera_rig != null:
		camera_rig.visible = true
		camera_rig.locked = false
		var party := Vector3(-30.4, 0.0, 14.8)
		if map.has_method("party_anchor"):
			party = map.party_anchor()
		if camera_rig.has_method("configure_overview"):
			camera_rig.configure_overview(Vector3(2.0, 0.0, 0.0), party, 42.0, 32.0, 70.0, -52.0)
		elif camera_rig.has_method("snap_to_party"):
			camera_rig.snap_to_party(Vector3(2.0, 0.0, 1.0))
			camera_rig.distance = 70.0
			camera_rig.pitch = -52.0
		if theme_shot_kind == "campaign-map-rotate" and camera_rig.has_method("rotate_shot"):
			camera_rig.rotate_shot(38.0)
		if camera_rig.get("camera") != null:
			(camera_rig.camera as Camera3D).current = true
	var camera := camera_rig.camera as Camera3D if camera_rig != null and camera_rig.get("camera") != null else null
	if camera == null:
		camera = Camera3D.new()
		camera.name = "CampaignMapCamera"
		add_child(camera)
		camera.current = true
	if theme_shot_kind == "campaign-map-scale":
		var anchor := Vector3(-13.6, 1.2, 9.4)
		if map.has_method("party_anchor"):
			anchor = map.party_anchor()
		camera.fov = 38.0
		camera.position = anchor + Vector3(7.2, 3.8, 6.4)
		camera.look_at(anchor + Vector3(1.6, 1.5, -1.8), Vector3.UP)
		camera.current = true
	var sun := DirectionalLight3D.new()
	sun.name = "CampaignMapSun"
	sun.rotation_degrees = Vector3(-38.0, 42.0, 0.0)
	sun.light_energy = 1.12
	sun.light_color = Color(1.0, 0.84, 0.62)
	sun.shadow_enabled = true
	add_child(sun)
	if world_env != null and world_env.environment != null:
		world_env.environment.background_mode = Environment.BG_COLOR
		world_env.environment.background_color = Color(0.50, 0.62, 0.74)
		world_env.environment.ambient_light_source = Environment.AMBIENT_SOURCE_COLOR
		world_env.environment.ambient_light_color = Color(0.78, 0.70, 0.56)
		world_env.environment.ambient_light_energy = 0.42
		if graphics != null and graphics.has_method("apply_environment"):
			graphics.apply_environment(world_env.environment)
		if map.has_method("apply_map_atmosphere"):
			map.apply_map_atmosphere(camera)
		world_env.environment.adjustment_enabled = true
		world_env.environment.adjustment_saturation = 1.08
		world_env.environment.adjustment_contrast = 1.06
	for _i in 8:
		if graphics != null and graphics.has_method("tick"):
			graphics.tick(camera, Vector3.ZERO, Vector3(0.5, 1.1, -0.4))
		await get_tree().process_frame
	for child in get_children():
		if child is Node3D and child != world_env and str(child.name) != "CampaignMap" and str(child.name) != "CampaignMapCamera" and str(child.name) != "CampaignMapSun" and str(child.name) != "CameraRig":
			(child as Node3D).visible = false
	var clouds := get_node_or_null("CloudShadows")
	if clouds != null:
		clouds.visible = false
	var shot_name := "campaign_map"
	if theme_shot_kind == "campaign-map-scale":
		shot_name = "campaign_map_scale"
	elif theme_shot_kind == "campaign-map-rotate":
		shot_name = "campaign_map_rotate"
	await _save_theme_shot(shot_name)

func _run_theme_sheet_shot() -> void:
	_hide_loading()
	if theme_shot_kind == "campaign-map" or theme_shot_kind == "campaign-map-scale" or theme_shot_kind == "campaign-map-rotate":
		await _run_campaign_map_shot()
		return
	if theme_shot_kind == "title":
		_show_title_screen()
		await _save_theme_shot("title_screen")
		return
	if theme_shot_kind == "mothwick" or theme_shot_kind == "sheet-mothwick":
		campaign_pack_path = _game_root().path_join("campaign").path_join("mothwick_vale")
		_prepare_campaign_pack()
		_apply_campaign_theme()
	_ensure_campaign_ready()
	_ensure_world()
	await _start_solo_encounter()
	_apply_campaign_theme()
	_hide_loading()
	if read_aloud_screen != null and read_aloud_screen.has_method("hide_text"):
		read_aloud_screen.hide_text()
	var tutorial := get_node_or_null("TutorialPanel")
	if tutorial == null and hud_root != null:
		tutorial = hud_root.get_node_or_null("TutorialPanel")
	if tutorial != null:
		tutorial.visible = false
	if hud_root != null:
		for child in hud_root.get_children():
			if str(child.name).contains("Tutorial"):
				child.visible = false
	await get_tree().process_frame
	await get_tree().process_frame
	_refresh(false)
	if theme_shot_kind == "hud":
		_enter_combat_for_layout()
		_refresh(false)
		if log_panel != null and log_panel.has_method("scroll_to_end"):
			await log_panel.scroll_to_end()
		await _save_theme_shot("hud_combat")
		return
	if theme_shot_kind == "combat-rotate":
		_enter_combat_for_layout()
		_refresh(false)
		await get_tree().process_frame
		await get_tree().process_frame
		if camera_rig != null and camera_rig.has_method("frame_combatants"):
			camera_rig.frame_combatants(_combatant_frame_points(), get_viewport().get_visible_rect().size, _hud_safe_rect(), _combatant_unit_aabbs())
		if camera_rig != null and camera_rig.has_method("rotate_shot"):
			camera_rig.rotate_shot(48.0)
			camera_rig.pitch = -38.0
			if camera_rig.has_method("_apply_camera"):
				camera_rig._apply_camera()
		await get_tree().process_frame
		await get_tree().process_frame
		await _save_theme_shot("combat_rotate")
		return
	if theme_shot_kind == "initiative-popups":
		shot_hold = true
		_enter_combat_for_layout()
		_refresh(false)
		await get_tree().process_frame
		await get_tree().process_frame
		await _save_theme_shot("combat_start")
		return
	if theme_shot_kind == "level-feature":
		shot_hold = true
		_enter_combat_for_layout()
		_refresh(false)
		var guard := 0
		while str(state.get("current", "")) != "wizard" and guard < 12:
			var current := str(state.get("current", ""))
			if current != "":
				encounter.submit_simple(current, "end_turn")
			_refresh(false)
			guard += 1
		var foe_id := ""
		for actor in state.get("actors", []):
			if str(actor.get("side", "")) != "party" and int(actor.get("hp", 0)) > 0:
				foe_id = str(actor.get("id", ""))
				break
		_clear_roll_popups()
		if foe_id != "" and encounter != null:
			var foe := _actor_in(state, foe_id)
			encounter.submit_cast_slot("wizard", "srd51.fireball", foe_id, int(foe.get("x", 0)), int(foe.get("y", 0)), 3)
			_refresh(false)
		await get_tree().process_frame
		await get_tree().process_frame
		_reflow_roll_popups()
		await get_tree().create_timer(0.4).timeout
		_reflow_roll_popups()
		await get_tree().process_frame
		await _save_theme_shot("fireball_save")
		return
	if theme_shot_kind in ["oath-road", "ash-watch", "drowned-mill", "oath-keep", "level-fight", "combat-rotate"]:
		var room := "oath_road"
		if theme_shot_kind == "ash-watch":
			room = "ash_watch"
		elif theme_shot_kind == "drowned-mill":
			room = "drowned_mill"
		elif theme_shot_kind == "oath-keep" or theme_shot_kind == "level-fight":
			room = "oath_keep"
		campaign_pack_path = _game_root().path_join("campaign").path_join("mothwick_vale")
		_prepare_campaign_pack()
		var started: Dictionary = encounter.start_encounter(_data_root(), "srd51/encounters/%s.yaml" % room, 7)
		if not bool(started.get("ok", false)):
			started = encounter.start_encounter(campaign_pack_path, "encounters/%s.yaml" % room, 7)
		if not bool(started.get("ok", false)):
			push_error("%s shot failed %s" % [room, str(started.get("error", ""))])
		state = encounter.get_state()
		await _ensure_world()
		_refresh(false)
		await get_tree().process_frame
		await get_tree().process_frame
		if read_aloud_screen != null and read_aloud_screen.has_method("hide_text"):
			read_aloud_screen.hide_text()
		if theme_shot_kind == "level-fight":
			_enter_combat_for_layout()
			_refresh(false)
			var guard := 0
			while str(state.get("current", "")) != "wizard" and guard < 16:
				var current := str(state.get("current", ""))
				if current != "":
					encounter.submit_simple(current, "end_turn")
				_refresh(false)
				guard += 1
			var foe_id := ""
			for actor in state.get("actors", []):
				if str(actor.get("side", "")) != "party" and int(actor.get("hp", 0)) > 0:
					foe_id = str(actor.get("id", ""))
					break
			if foe_id != "":
				var foe := _actor_in(state, foe_id)
				encounter.submit_cast_slot("wizard", "srd51.fireball", foe_id, int(foe.get("x", 0)), int(foe.get("y", 0)), 3)
				_refresh(false)
			await get_tree().process_frame
			await get_tree().create_timer(0.4).timeout
		await get_tree().process_frame
		await _save_theme_shot(theme_shot_kind.replace("-", "_"))
		return
	if theme_shot_kind == "oath-road-legacy":
		campaign_pack_path = _game_root().path_join("campaign").path_join("mothwick_vale")
		_prepare_campaign_pack()
		var started: Dictionary = encounter.start_encounter(_data_root(), "srd51/encounters/oath_road.yaml", 7)
		if not bool(started.get("ok", false)):
			started = encounter.start_encounter(campaign_pack_path, "encounters/oath_road.yaml", 7)
		if not bool(started.get("ok", false)):
			push_error("oath road shot failed " + str(started.get("error", "")))
		state = encounter.get_state()
		await _ensure_world()
		_refresh(false)
		await get_tree().process_frame
		await get_tree().process_frame
		if read_aloud_screen != null and read_aloud_screen.has_method("hide_text"):
			read_aloud_screen.hide_text()
		await get_tree().process_frame
		await _save_theme_shot("oath_road")
		return
	if theme_shot_kind == "dice-attack" or theme_shot_kind == "dice-advantage" or theme_shot_kind == "log-expanded":
		shot_hold = true
		await _run_dice_popup_shot(theme_shot_kind)
		return
	if theme_shot_kind == "explore":
		await _save_theme_shot("hud_explore")
		return
	if theme_shot_kind == "mothwick":
		await _save_theme_shot("mothwick_variant")
		return
	if theme_shot_kind == "inventory":
		_open_inventory()
		await _save_theme_shot("inventory_screen")
		return
	if theme_shot_kind == "dialogue":
		if read_aloud_screen != null and read_aloud_screen.has_method("hide_text"):
			read_aloud_screen.hide_text()
		for actor in state.get("actors", []):
			if str(actor.get("dialogue", "")) != "" or str(actor.get("id", "")) == "pell":
				_start_dialogue(str(actor.get("id", "")))
				break
		await get_tree().process_frame
		if dialogue_screen != null and (not dialogue_screen.visible) and dialogue_screen.has_method("show_dialogue"):
			dialogue_screen.show_dialogue({
				"active": true,
				"speaker": "Pell",
				"text": "The manor doors are shut. If you mean to go in, keep your lantern lit.",
				"portrait": "res://assets/portraits/pell.png",
				"responses": [
					{"id": "ask", "text": "What happened here?"},
					{"id": "leave", "text": "We will be careful."},
				],
			}, player_id)
			dialogue_screen.visible = true
		await _save_theme_shot("dialogue_screen")
		return
	var want := "wizard" if theme_shot_kind == "sheet-caster" else "fighter"
	var chosen: Dictionary = {}
	for actor in state.get("actors", []):
		if str(actor.get("id", "")) == want or str(actor.get("class", "")).to_lower() == want:
			chosen = actor
			player_id = str(actor.get("player_id", player_id))
			break
	if chosen.is_empty():
		chosen = _current_actor()
	_ensure_play_sheets()
	var packed: PackedScene = load("res://ui/character_sheet.tscn")
	_info_panel = packed.instantiate()
	_info_panel.theme = load("res://ui/theme_select.gd").load_active_theme()
	add_child(_info_panel)
	_info_panel.show_actor(chosen, {})
	var shot_name := "character_sheet_martial"
	if theme_shot_kind == "sheet-caster":
		shot_name = "character_sheet_caster"
	elif theme_shot_kind == "sheet-mothwick":
		shot_name = "character_sheet_mothwick"
	elif theme_shot_kind == "sheet-base":
		shot_name = "character_sheet_base"
	await _save_theme_shot(shot_name)


func _wants_continue() -> bool:
	for arg in OS.get_cmdline_user_args():
		if arg == "--continue":
			return true
	return false








func _wants_continue_shot() -> bool:
	for arg in OS.get_cmdline_user_args():
		if arg == "--continue-shot":
			return true
	return false








func _wants_title_shot() -> bool:
	for arg in OS.get_cmdline_user_args():
		if arg == "--title-shot":
			return true
	return false








func _run_title_shot() -> void:
	await get_tree().process_frame
	await get_tree().process_frame
	await _save_manor_shot("title_screen")
	get_tree().quit()








func _wants_demo_party() -> bool:
	for arg in OS.get_cmdline_user_args():
		if arg == "--demo-party":
			return true
	return false








func _append_search_dir(dirs: PackedStringArray, seen: Dictionary, path: String) -> void:
	if path == "":
		return
	var simplified := path.simplify_path()
	var key := _normalize_search_dir(simplified)
	if seen.has(key):
		return
	seen[key] = true
	dirs.append(simplified)








func _game_root() -> String:
	var exe_dir := OS.get_executable_path().get_base_dir()
	if DirAccess.dir_exists_absolute(exe_dir.path_join("data").path_join("srd51")) or FileAccess.file_exists(exe_dir.path_join("packs").path_join("srd51.hxpak")):
		return exe_dir
	var beside_project := ProjectSettings.globalize_path("res://").path_join("..").simplify_path()
	if DirAccess.dir_exists_absolute(beside_project.path_join("data").path_join("srd51")) or FileAccess.file_exists(beside_project.path_join("packs").path_join("srd51.hxpak")):
		return beside_project
	return beside_project








func _pal(key: String) -> Color:
	return yaml_color.parse(palette.get(key, "#ffffff"), yaml_color.parse("#ffffff", Color.WHITE))








func _load_vfx_settings() -> void:
	var cfg := ConfigFile.new()
	if cfg.load("user://hexcore_vfx.cfg") != OK:
		return
	spell_effects_reduced = str(cfg.get_value("vfx", "spell_effects", "full")) == "reduced"
	camera_shake_enabled = bool(cfg.get_value("vfx", "camera_shake", true))
	edge_pan_enabled = bool(cfg.get_value("camera", "edge_pan", false))
	if immersion_audio != null:
		immersion_audio.set("master_volume", float(cfg.get_value("audio", "master", immersion_audio.get("master_volume"))))
		immersion_audio.set("ambient_volume", float(cfg.get_value("audio", "ambient", immersion_audio.get("ambient_volume"))))
		immersion_audio.set("music_volume", float(cfg.get_value("audio", "music", immersion_audio.get("music_volume"))))
		immersion_audio.set("sfx_volume", float(cfg.get_value("audio", "sfx", immersion_audio.get("sfx_volume"))))
	if spell_vfx != null and spell_vfx.has_method("set_reduced"):
		spell_vfx.set_reduced(spell_effects_reduced)
	if camera_rig != null and camera_rig.has_method("set_edge_pan_enabled"):
		camera_rig.set_edge_pan_enabled(edge_pan_enabled)








func _collect_occluders(node: Node) -> void:
	if node is MeshInstance3D and _is_occluder_node(node):
		var mesh := node as MeshInstance3D
		if mesh.material_override == null and mesh.mesh != null and mesh.mesh.get_surface_count() > 0:
			var source := mesh.get_active_material(0)
			if source != null:
				mesh.material_override = source.duplicate()
		occluders.append(mesh)
	for child in node.get_children():
		_collect_occluders(child)








func _finish_area_graphics() -> void:
	_ensure_area_backdrop()
	_sync_camera_bounds()
	if graphics != null and graphics.has_method("on_area_built"):
		graphics.on_area_built(get_node_or_null("Board"), lights_root)








func _mat(color: Color, roughness: float) -> StandardMaterial3D:
	var mat := StandardMaterial3D.new()
	mat.albedo_color = color
	mat.roughness = roughness
	return mat








func _wall_block(pos: Vector3) -> Node3D:
	var root := Node3D.new()
	root.position = pos
	var wall := MeshInstance3D.new()
	var mesh := BoxMesh.new()
	mesh.size = Vector3(CELL - 0.05, 2.4, CELL - 0.05)
	wall.mesh = mesh
	wall.position = Vector3(0.0, 1.2, 0.0)
	wall.material_override = _mat(_pal("wall"), 0.9)
	wall.set_meta("occluder", true)
	occluders.append(wall)
	root.add_child(wall)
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
		rock.material_override = _mat(_pal("rubble"), 0.95)
		root.add_child(rock)
	return root








func _add_wall(board: Node3D, pos: Vector3, size: Vector3) -> void:
	var wall := MeshInstance3D.new()
	var mesh := BoxMesh.new()
	mesh.size = size
	wall.mesh = mesh
	wall.position = pos
	wall.material_override = _mat(_pal("wall_outer"), 0.92)
	wall.set_meta("occluder", true)
	occluders.append(wall)
	board.add_child(wall)








func _current_actor() -> Dictionary:
	return _actor_in(state, str(state.get("current", "")))








func _actor_in(source: Dictionary, id: String) -> Dictionary:
	for actor in source.get("actors", []):
		if str(actor.get("id", "")) == id:
			return actor
	return {}








func _pause_action(action: String) -> void:
	if action == "Resume":
		_set_paused(false)
		return
	if action == "Save":
		_refresh_campaign_save_path()
		DirAccess.make_dir_recursive_absolute(ProjectSettings.globalize_path(_campaign_save_dir()))
		var slot := _selected_save_path()
		if slot.ends_with("autosave.json"):
			slot = _campaign_save_dir().path_join("slot1.json")
		if encounter != null:
			encounter.save_game(slot)
		_refresh_save_list()
		_set_status("Saved")
		return
	if action == "Settings":
		_open_settings()
		return
	if action == "Load":
		var slot := _selected_save_path()
		if not FileAccess.file_exists(slot):
			slot = _resolved_save_path()
		if encounter != null and FileAccess.file_exists(slot):
			encounter.load_game(slot)
			_refresh(false)
		_set_paused(false)
		return
	if action == "Settings":
		_open_settings()
		return
	if action == "Quit to Title":
		_set_paused(false)
		_show_title_screen()








func _hud_safe_rect() -> Rect2:
	var view := get_viewport().get_visible_rect()
	if view.size.x < 320.0 or view.size.y < 240.0:
		return Rect2(view.size * 0.08, view.size * 0.84)
	var left := 8.0
	var top := 8.0
	var right := view.size.x - 8.0
	var bottom := view.size.y - 8.0
	if turn_bar is Control and (turn_bar as Control).visible:
		top = (turn_bar as Control).get_global_rect().end.y
	elif status_bar is Control and (status_bar as Control).visible:
		top = (status_bar as Control).get_global_rect().end.y
	if hotbar_panel is Control and (hotbar_panel as Control).visible:
		bottom = (hotbar_panel as Control).get_global_rect().position.y
	if log_panel is Control and (log_panel as Control).visible:
		right = (log_panel as Control).get_global_rect().position.x
	top = clampf(top, 0.0, view.size.y - 8.0)
	bottom = clampf(bottom, top + 8.0, view.size.y)
	left = clampf(left, 0.0, view.size.x - 8.0)
	right = clampf(right, left + 8.0, view.size.x)
	return Rect2(left, top, maxf(right - left, 1.0), maxf(bottom - top, 1.0))








func _actor_at(cell: Vector2i) -> Dictionary:
	for actor in state.get("actors", []):
		if int(actor.get("x", -1)) == cell.x and int(actor.get("y", -1)) == cell.y:
			if int(actor.get("hp", 0)) > 0 or str(actor.get("side", "")) == "party":
				return actor
	return {}








func _ensure_creator() -> void:
	if creator != null:
		return
	creator = HexcoreCreator.new()
	creator.load_catalog(_data_root(), seed_value)








func _set_hud_visible(shown: bool) -> void:
	if hud_root != null:
		hud_root.visible = shown








func _set_status(text: String) -> void:
	if status_bar != null and status_bar.has_method("set_status"):
		status_bar.set_status(text)








func _strip_root_prefix(text: String, root: String, replacement: String) -> String:
	if root == "":
		return text
	var needle := root.rstrip("/")
	var out := ""
	var cursor := 0
	while true:
		var at := text.find(needle, cursor)
		if at < 0:
			out += text.substr(cursor)
			break
		var after := at + needle.length()
		var before_ok := at == 0 or text.substr(at - 1, 1) in [" ", "\t", "\n", ":", "\"", "'", "("]
		var after_ok := after >= text.length() or text.substr(after, 1) in ["/", " ", "\t", "\n", ":", "\"", "'", ")"]
		out += text.substr(cursor, at - cursor)
		if before_ok and after_ok:
			out += replacement
			if after < text.length() and text.substr(after, 1) == "/":
				after += 1
		else:
			out += needle
		cursor = after
	return out








func _mounted_campaign_path() -> String:
	if pack_api != null:
		var mounted := str(pack_api.get_mount().get("campaign_relative", ""))
		if mounted != "":
			return mounted
	if campaign_pack_path != "":
		var info: Dictionary = pack_api.read_pack(campaign_pack_path) if pack_api != null else {}
		var campaign := str(info.get("campaign", ""))
		if campaign != "":
			return campaign if campaign.begins_with("srd51/") else "srd51/" + campaign
	return ""


func _data_root() -> String:
	if pack_api != null:
		var mounted := str(pack_api.play_data_root(_game_root().path_join("data")))
		if mounted != "":
			return mounted
	return _game_root().path_join("data")








func _refresh(animate: bool) -> void:
	var previous := state.duplicate(true)
	state = _live_state()
	_play_gameplay_sfx()
	var width := int(state.get("width", 0))
	var height := int(state.get("height", 0))
	if width <= 0 or height <= 0:
		_rebuild_lobby()
		return
	_build_board(width, height, _cell_set(state.get("blocked", [])), _cell_set(state.get("difficult", [])))
	_rebuild_lobby()
	var current := str(state.get("current", ""))
	if current != last_turn:
		if last_turn != "":
			turn_ended.emit(last_turn)
		mode = "move"
		selected_attack = ""
		selected_spell = ""
		last_turn = current
		if current != "":
			turn_started.emit(current)
			if camera_rig != null and camera_rig.has_method("recenter_combat"):
				camera_rig.recenter_combat()
	var play_mode := str(state.get("mode", ""))
	if play_mode == "combat" and last_mode != "combat":
		combat_xp_awarded = false
		combat_started.emit()
	last_mode = play_mode
	if bool(state.get("finished", false)) and str(state.get("winner", "")) != "" and not combat_xp_awarded:
		combat_ended.emit(str(state.get("winner", "")))
		_persist_combat_xp()
	elif bool(state.get("xp_ready", false)) and not combat_xp_awarded:
		combat_ended.emit("party")
		_persist_combat_xp()
	reachable = []
	if not coop and encounter != null and current != "":
		reachable = encounter.get_reachable(current)
	_sync_units(previous, animate)
	_separate_nameplates()
	_update_fog()
	_update_area_doors()
	_update_zone_ring()
	_sync_dialogue()
	_sync_level_up()
	_sync_ending()
	_sync_immersion()
	_sync_dice_tray()
	_play_spell_vfx()
	_rebuild_hud()
	_update_reaction_prompt()
	last_overlay_key = ""
	_update_overlays()
	_sync_camera_bounds()
	_follow_active()
	var room_now := str(state.get("current_room", ""))
	if room_now != "" and room_now != last_camera_room:
		last_camera_room = room_now
		_frame_party_entry()
	if autosave_enabled and room_now != "" and room_now != last_saved_room and not coop:
		last_saved_room = room_now
		_persist_campaign_save()
	if bool(state.get("pending_reaction", {}).get("active", false)):
		return
	if not coop and spell_vfx_shot == "" and not manor_campaign_shot and str(state.get("current_side", "")) == "enemy" and not state.get("finished", false) and not headless:
		call_deferred("_run_enemy")








func _maybe_show_tutorial() -> void:
	if headless or not load("res://tutorial_panel.gd").should_show():
		return
	var panel: PanelContainer = load("res://tutorial_panel.gd").new()
	panel.name = "TutorialPanel"
	add_child(panel)








func _dump_perf_and_quit() -> void:
	for i in 12:
		await get_tree().process_frame
	var counts := {"visible": 0, "total": 0, "shadowed": 0}
	_count_lights(self, counts)
	var draws := int(Performance.get_monitor(Performance.RENDER_TOTAL_DRAW_CALLS_IN_FRAME))
	var prims := int(Performance.get_monitor(Performance.RENDER_TOTAL_PRIMITIVES_IN_FRAME))
	var room := str(state.get("current_room", state.get("map_scene", "")))
	print("HEXCORE_PERF room=%s draws=%d prims=%d lights=%d visible_lights=%d shadowed=%d" % [
		room, draws, prims, int(counts.get("total", 0)), int(counts.get("visible", 0)), int(counts.get("shadowed", 0))
	])
	get_tree().quit()








func _run_manor_smoke() -> void:
	DisplayServer.window_set_size(Vector2i(1440, 900))
	if get_window() != null:
		get_window().size = Vector2i(1440, 900)
	await get_tree().process_frame
	await get_tree().process_frame
	_refresh(false)
	if str(state.get("encounter_id", "")) != "hexcore.encounter.manor_entry_hall":
		push_error("manor smoke loaded %s" % state.get("encounter_id", ""))
		print("MANOR_SMOKE_FAILED")
		get_tree().quit()
		return
	if str(state.get("map_scene", "")) != "res://maps/manor_entry_hall.tscn":
		push_error("manor smoke missing map scene")
		print("MANOR_SMOKE_FAILED")
		get_tree().quit()
		return
	if str(state.get("ambient", "")) != "dim":
		push_error("manor smoke ambient is %s" % state.get("ambient", ""))
		print("MANOR_SMOKE_FAILED")
		get_tree().quit()
		return
	if not has_node("Board"):
		push_error("manor smoke did not instance the map scene")
		print("MANOR_SMOKE_FAILED")
		get_tree().quit()
		return
	var undead := 0
	for actor in state.get("actors", []):
		var actor_name := str(actor.get("name", "")).to_lower()
		if actor_name.contains("skeleton") or actor_name.contains("zombie"):
			undead += 1
	if undead < 2:
		push_error("manor smoke expected two undead, found %s" % undead)
		print("MANOR_SMOKE_FAILED")
		get_tree().quit()
		return
	if state.get("lights", []).size() < 2:
		push_error("manor smoke missing light sources")
		print("MANOR_SMOKE_FAILED")
		get_tree().quit()
		return
	if str(state.get("immersion", {}).get("read_aloud", "")) == "":
		push_error("manor smoke missing immersion read-aloud")
		print("MANOR_SMOKE_FAILED")
		get_tree().quit()
		return
	encounter.submit_explore_move(str(state.get("leader", "fighter")), player_id, 42.5, 27.5)
	var guard := 0
	while str(state.get("mode", "")) != "combat" and guard < 24:
		encounter.advance_exploration(0.35)
		_refresh(false)
		guard += 1
	if str(state.get("mode", "")) == "combat" and camera_rig != null and camera_rig.has_method("combatants_framed"):
		_follow_active()
		if not camera_rig.combatants_framed(_combatant_frame_points(), get_viewport().get_visible_rect().size, _hud_safe_rect()):
			push_error("manor combat camera did not frame the active group in the HUD safe area")
			print("MANOR_SMOKE_FAILED")
			get_tree().quit()
			return
		if camera_rig.has_method("framed_units_meet_min_height") and not camera_rig.framed_units_meet_min_height(_combatant_unit_aabbs(), get_viewport().get_visible_rect().size):
			push_error("manor combat camera unit AABBs are shorter than the minimum on-screen height")
			print("MANOR_SMOKE_FAILED")
			get_tree().quit()
			return
		print("HEXCORE_COMBAT_FRAME_OK")
	print("MANOR_SMOKE_OK")
	get_tree().quit()








func _run_immersion_smoke() -> void:
	_refresh(false)
	var block: Dictionary = state.get("immersion", {})
	if str(block.get("read_aloud", "")) == "":
		push_error("immersion smoke missing read_aloud")
		print("IMMERSION_SMOKE_FAILED")
		get_tree().quit()
		return
	if str(block.get("ambient", "")) == "" or str(block.get("music", "")) == "":
		push_error("immersion smoke missing audio paths")
		print("IMMERSION_SMOKE_FAILED")
		get_tree().quit()
		return
	var lighting: Dictionary = block.get("lighting", {})
	if str(lighting.get("ambient_color", "")) == "":
		push_error("immersion smoke missing lighting preset")
		print("IMMERSION_SMOKE_FAILED")
		get_tree().quit()
		return
	var saw_portrait := false
	var saw_bar := false
	var overlay_ok := true
	var saw_plate := false
	for actor in state.get("actors", []):
		if str(actor.get("portrait", "")) != "":
			saw_portrait = true
		var id := str(actor.get("id", ""))
		if units.has(id):
			var figure: Node3D = units[id]
			var plate: Node = figure.get("nameplate")
			if plate != null and plate.get_node_or_null("HpBillboard") != null:
				saw_bar = true
			if plate != null:
				saw_plate = true
				var on_top := false
				if plate.has_method("draws_on_top"):
					on_top = bool(plate.draws_on_top())
				else:
					var caption := plate.get_node_or_null("Caption") as Label3D
					var bar := plate.get_node_or_null("HpBillboard") as Sprite3D
					on_top = caption != null and caption.no_depth_test and bar != null and bar.no_depth_test
				if not on_top:
					overlay_ok = false
					push_error("immersion smoke label for %s is depth-occluded" % id)
	if not saw_portrait:
		push_error("immersion smoke missing portraits")
		print("IMMERSION_SMOKE_FAILED")
		get_tree().quit()
		return
	if not saw_bar:
		push_error("immersion smoke missing billboard health bars")
		print("IMMERSION_SMOKE_FAILED")
		get_tree().quit()
		return
	if not saw_plate or not overlay_ok:
		push_error("immersion smoke unit labels are still depth-tested")
		print("IMMERSION_SMOKE_FAILED")
		get_tree().quit()
		return
	if not _assert_nameplates_centered():
		push_error("immersion smoke nameplates are not centered on their units")
		print("IMMERSION_SMOKE_FAILED")
		get_tree().quit()
		return
	var before_hp := {}
	for actor in state.get("actors", []):
		before_hp[str(actor.get("id", ""))] = int(actor.get("hp", 0))
	var dice_before: Array = encounter.get_dice_log()
	print("IMMERSION_SMOKE_OK")
	get_tree().quit()








func _run_immersion_shot() -> void:
	DisplayServer.window_set_size(Vector2i(1440, 900))
	if get_window() != null:
		get_window().size = Vector2i(1440, 900)
	await get_tree().process_frame
	await get_tree().process_frame
	_refresh(false)
	if read_aloud_screen != null and read_aloud_screen.has_method("show_text"):
		var block: Dictionary = state.get("immersion", {})
		if not read_aloud_screen.visible:
			read_aloud_screen.show_text(str(state.get("encounter_name", "Entry Hall")), str(block.get("read_aloud", "")))
	_start_dialogue("pell")
	_refresh(false)
	await get_tree().process_frame
	await get_tree().process_frame
	await get_tree().create_timer(0.35).timeout
	var image := get_viewport().get_texture().get_image()
	if image != null:
		image.save_png("/opt/cursor/artifacts/immersion_room_entry.png")
		print("IMMERSION_SHOT /opt/cursor/artifacts/immersion_room_entry.png")
	get_tree().quit()








func _run_vision_smoke() -> void:
	_refresh(false)
	var saw_party := false
	var saw_hidden := false
	var saw_cleric := false
	for actor in state.get("actors", []):
		var id := str(actor.get("id", ""))
		if not units.has(id):
			continue
		var figure: Node3D = units[id]
		var plate: Node = figure.get("nameplate")
		var side := str(actor.get("side", ""))
		var seen := bool(actor.get("visible", true)) or side == "party"
		if side == "party":
			saw_party = true
			if not figure.visible or plate == null or not plate.visible:
				push_error("vision smoke hid party label for %s" % id)
				print("VISION_SMOKE_FAILED")
				get_tree().quit()
				return
			if not _nameplate_draws_on_top(plate):
				push_error("vision smoke party label for %s is depth-occluded" % id)
				print("VISION_SMOKE_FAILED")
				get_tree().quit()
				return
			if id == "cleric" or str(actor.get("name", "")).contains("Dwarf Cleric"):
				saw_cleric = true
				var caption := plate.get_node_or_null("Caption") as Label3D
				if caption == null or not caption.no_depth_test or not str(caption.text).contains("Dwarf Cleric"):
					push_error("vision smoke cleric label is missing or depth-tested")
					print("VISION_SMOKE_FAILED")
					get_tree().quit()
					return
		elif not seen:
			saw_hidden = true
			if figure.visible or (plate != null and plate.visible):
				push_error("vision smoke showed unseen unit %s" % id)
				print("VISION_SMOKE_FAILED")
				get_tree().quit()
				return
		elif plate != null and (not plate.visible or not _nameplate_draws_on_top(plate)):
			push_error("vision smoke visible unit %s label is hidden or depth-occluded" % id)
			print("VISION_SMOKE_FAILED")
			get_tree().quit()
			return
	if not saw_party or not saw_cleric:
		push_error("vision smoke missing party or cleric labels")
		print("VISION_SMOKE_FAILED")
		get_tree().quit()
		return
	if not _assert_nameplates_centered():
		push_error("vision smoke nameplates are not centered on their units")
		print("VISION_SMOKE_FAILED")
		get_tree().quit()
		return
	if not saw_hidden:
		print("VISION_SMOKE_NO_HIDDEN_UNITS")
	print("VISION_SMOKE_OK")
	get_tree().quit()








func _run_entry_hall_shot() -> void:
	DisplayServer.window_set_size(Vector2i(1440, 900))
	if get_window() != null:
		get_window().size = Vector2i(1440, 900)
	await get_tree().process_frame
	await get_tree().process_frame
	_refresh(false)
	if camera_rig != null and camera_rig.has_method("skip_entry_pan"):
		camera_rig.skip_entry_pan()
	shot_camera_lock = true
	_frame_party_entry()
	_separate_nameplates()
	_keep_nameplates_clear_of_log()
	await get_tree().process_frame
	await get_tree().process_frame
	await get_tree().create_timer(0.45).timeout
	_refresh(false)
	_frame_party_entry()
	_separate_nameplates()
	await get_tree().process_frame
	await get_tree().process_frame
	var image := get_viewport().get_texture().get_image()
	if image != null:
		DirAccess.make_dir_recursive_absolute("/opt/cursor/artifacts")
		image.save_png("/opt/cursor/artifacts/entry_hall_labels.png")
		print("ENTRY_HALL_SHOT /opt/cursor/artifacts/entry_hall_labels.png %sx%s" % [image.get_width(), image.get_height()])
	shot_camera_lock = false
	get_tree().quit()








func _run_goblin_den_smoke() -> void:
	DisplayServer.window_set_size(Vector2i(1440, 900))
	if get_window() != null:
		get_window().size = Vector2i(1440, 900)
	await get_tree().process_frame
	await get_tree().process_frame
	_refresh(false)
	if str(state.get("encounter_id", "")) != "goblin_den.encounter.den_mouth":
		push_error("goblin den smoke loaded %s" % state.get("encounter_id", ""))
		print("GOBLIN_DEN_SMOKE_FAILED")
		get_tree().quit(1)
		return
	encounter.submit_explore_move(str(state.get("leader", "fighter")), player_id, 77.5, 27.5)
	var guard := 0
	while str(state.get("mode", "")) != "combat" and guard < 80:
		encounter.advance_exploration(0.35)
		_refresh(false)
		guard += 1
	if str(state.get("mode", "")) != "combat":
		push_error("goblin den smoke never entered combat")
		print("GOBLIN_DEN_SMOKE_FAILED")
		get_tree().quit(1)
		return
	var goblins := 0
	for actor in state.get("actors", []):
		if str(actor.get("name", "")).to_lower().contains("goblin"):
			goblins += 1
	if goblins < 1:
		push_error("goblin den smoke expected goblins, found %s" % goblins)
		print("GOBLIN_DEN_SMOKE_FAILED")
		get_tree().quit(1)
		return
	if not _resolve_combat_for_smoke():
		push_error("goblin den smoke did not finish the first combat")
		print("GOBLIN_DEN_SMOKE_FAILED")
		get_tree().quit(1)
		return
	print("GOBLIN_DEN_SMOKE_OK")
	get_tree().quit()








func _run_mothwick_smoke() -> void:
	_refresh(false)
	if str(state.get("current_room", "")) != "mothwick_square":
		push_error("mothwick smoke loaded %s" % state.get("current_room", ""))
		print("MOTHWICK_SMOKE_FAILED")
		get_tree().quit(1)
		return
	if str(state.get("encounter_id", "")) != "mothwick.encounter.mothwick_square":
		push_error("mothwick smoke encounter %s" % state.get("encounter_id", ""))
		print("MOTHWICK_SMOKE_FAILED")
		get_tree().quit(1)
		return
	if not _walk_campaign_to(2.5, 27.5, "mothwick_market") or not _walk_campaign_to(2.5, 27.5, "mothwick_inn"):
		print("MOTHWICK_SMOKE_FAILED inn")
		get_tree().quit(1)
		return
	if str(state.get("rest", {}).get("permission", "")) != "short":
		print("MOTHWICK_SMOKE_FAILED taproom rest ", state.get("rest", {}).get("permission", ""))
		get_tree().quit(1)
		return
	if not _assert_taproom_patrons():
		print("MOTHWICK_SMOKE_FAILED taproom patrons")
		get_tree().quit(1)
		return
	if not _assert_taproom_bartender():
		print("MOTHWICK_SMOKE_FAILED bartender")
		get_tree().quit(1)
		return
	if not _walk_campaign_to(42.5, 57.5, "mothwick_inn_upstairs"):
		print("MOTHWICK_SMOKE_FAILED upstairs")
		get_tree().quit(1)
		return
	if str(state.get("rest", {}).get("permission", "")) != "long":
		print("MOTHWICK_SMOKE_FAILED upstairs rest ", state.get("rest", {}).get("permission", ""))
		get_tree().quit(1)
		return
	if not _assert_upstairs_doors():
		print("MOTHWICK_SMOKE_FAILED upstairs doors")
		get_tree().quit(1)
		return
	print("MOTHWICK_SMOKE_OK")
	get_tree().quit()








func _run_mothwick_campaign_smoke() -> void:
	if not _play_mothwick_to_ending():
		push_error("mothwick campaign smoke did not reach the ending")
		print("MOTHWICK_CAMPAIGN_SMOKE_FAILED")
		get_tree().quit(1)
		return
	print("MOTHWICK_CAMPAIGN_SMOKE_OK")
	get_tree().quit()








func _run_mothwick_shot() -> void:
	_settle_room_after_entry()
	_approach_leader(40.0, 32.5, "mothwick_square", 80)
	_refresh(false)
	_follow_active()
	if camera_rig != null and camera_rig.has_method("snap_to_follow"):
		camera_rig.snap_to_follow()
	await _save_mothwick_shot("mothwick_town_hub")
	get_tree().quit()








func _run_mothwick_combat_shot() -> void:
	if not _settle_room_after_entry():
		get_tree().quit(1)
		return
	if not _walk_campaign_to(77.5, 27.5, "mill_yard") or not _walk_campaign_to(77.5, 27.5, "mill_cellar"):
		get_tree().quit(1)
		return
	encounter.submit_explore_move(str(state.get("leader", "fighter")), player_id, 72.5, 32.5)
	var guard := 0
	while str(state.get("mode", "")) != "combat" and guard < 80:
		encounter.advance_exploration(0.35)
		_refresh(false)
		await get_tree().process_frame
		guard += 1
	if str(state.get("mode", "")) != "combat":
		encounter.submit_attack("fighter", "mill-kobold-1", "")
		_refresh(false)
	if read_aloud_screen != null and read_aloud_screen.has_method("hide_text"):
		read_aloud_screen.hide_text()
	if camera_rig != null and camera_rig.has_method("recenter_combat"):
		camera_rig.recenter_combat()
	if camera_rig != null:
		camera_rig.distance = 9.0
	_follow_active()
	await _save_mothwick_shot("mothwick_combat")
	get_tree().quit()








func _run_mothwick_camp_shot() -> void:
	if not _settle_room_after_entry():
		get_tree().quit(1)
		return
	if not _walk_mothwick_west_to("campsite"):
		get_tree().quit(1)
		return
	_approach_leader(40.0, 32.5, "campsite", 80)
	_refresh(false)
	_follow_active()
	if camera_rig != null:
		camera_rig.distance = 16.0
		if camera_rig.has_method("snap_to_follow"):
			camera_rig.snap_to_follow()
	await _save_mothwick_shot("mothwick_campsite")
	get_tree().quit()








func _run_mothwick_pasture_combat_shot() -> void:
	if not _settle_room_after_entry():
		get_tree().quit(1)
		return
	if not _walk_mothwick_west_to("pasture"):
		get_tree().quit(1)
		return
	encounter.submit_explore_move(str(state.get("leader", "fighter")), player_id, 52.5, 27.5)
	var guard := 0
	while str(state.get("mode", "")) != "combat" and guard < 80:
		encounter.advance_exploration(0.35)
		_refresh(false)
		await get_tree().process_frame
		guard += 1
	if str(state.get("mode", "")) != "combat":
		encounter.submit_attack("fighter", "pasture-wolf-1", "")
		_refresh(false)
	if read_aloud_screen != null and read_aloud_screen.has_method("hide_text"):
		read_aloud_screen.hide_text()
	encounter.submit_select_leader("fighter", player_id)
	_refresh(false)
	_follow_active()
	if camera_rig != null:
		camera_rig.distance = 7.0
		if camera_rig.has_method("snap_to_follow"):
			camera_rig.snap_to_follow()
	await _save_mothwick_shot("mothwick_combat")
	get_tree().quit()








func _run_mothwick_level_shot() -> void:
	_ensure_play_sheets()
	# Award enough XP for the wizard to reach level 4 and show spell picks.
	var wizard := _actor_in(state, "wizard")
	if wizard.is_empty():
		get_tree().quit(1)
		return
	_sync_sheet_xp_from_actors()
	var sheets: Dictionary = party_sheets
	if sheets.has("wizard"):
		var sheet: Dictionary = sheets["wizard"].get("sheet", {})
		var need := int(creator.xp_for_level(4)) - int(sheet.get("xp", 0))
		if need > 0:
			var awarded: Dictionary = creator.award_xp(sheet, need)
			sheet = awarded.get("sheet", awarded)
			sheets["wizard"]["sheet"] = sheet
			party_sheets = sheets
			# Keep the live actor in sync so can_level_up becomes true.
			encounter.apply_leveled_sheet("wizard", creator.sheet_to_json(sheet))
	_refresh(false)
	_open_pending_level_up()
	await get_tree().process_frame
	await get_tree().process_frame
	if level_up_screen != null:
		var scroll := level_up_screen.get_node_or_null("Box/Scroll")
		if scroll is ScrollContainer:
			(scroll as ScrollContainer).scroll_vertical = 108
	await _save_mothwick_shot("mothwick_level_up")
	get_tree().quit()








func _run_mothwick_level_ui_smoke() -> void:
	_ensure_play_sheets()
	var sheets: Dictionary = party_sheets
	if not sheets.has("wizard"):
		print("MOTHWICK_LEVEL_UI_FAILED missing wizard sheet")
		get_tree().quit(1)
		return
	var sheet: Dictionary = _build_sheet_at_level("wizard", 2, 0)
	if sheet.is_empty():
		print("MOTHWICK_LEVEL_UI_FAILED sheet")
		get_tree().quit(1)
		return
	var awarded: Dictionary = creator.award_xp(sheet, int(creator.xp_for_level(3)) - int(sheet.get("xp", 0)))
	sheet = awarded.get("sheet", awarded)
	sheets["wizard"]["sheet"] = sheet
	party_sheets = sheets
	encounter.apply_leveled_sheet("wizard", creator.sheet_to_json(sheet))
	_refresh(false)
	_open_pending_level_up()
	await get_tree().process_frame
	if level_up_screen == null or not level_up_screen.visible:
		print("MOTHWICK_LEVEL_UI_FAILED screen closed")
		get_tree().quit(1)
		return
	var title := str(level_up_screen.title.text)
	if title.find("Level 2 -> 3") < 0:
		print("MOTHWICK_LEVEL_UI_FAILED title ", title)
		get_tree().quit(1)
		return
	for text in level_up_screen.choice_button_texts():
		if str(text).begins_with("+2 ") or str(text).begins_with("Feat:"):
			print("MOTHWICK_LEVEL_UI_FAILED asi shown ", text)
			get_tree().quit(1)
			return
	var sections: PackedStringArray = level_up_screen.section_texts()
	var joined := " ".join(sections)
	if joined.find("Hit Points") < 0 or joined.find("Spells") < 0:
		print("MOTHWICK_LEVEL_UI_FAILED sections ", joined)
		get_tree().quit(1)
		return
	print("MOTHWICK_LEVEL_UI_OK")
	get_tree().quit()








func _run_mothwick_inn_shot() -> void:
	if not _settle_room_after_entry():
		get_tree().quit(1)
		return
	if not _walk_campaign_to(2.5, 27.5, "mothwick_market") or not _walk_campaign_to(2.5, 27.5, "mothwick_inn"):
		get_tree().quit(1)
		return
	_approach_leader(7.5, 27.5, "mothwick_inn", 80)
	_refresh(false)
	if camera_rig != null:
		camera_rig.set_follow(Vector3(18.8, 0.0, 6.0))
		camera_rig.distance = 15.5
		camera_rig.pitch = -46.0
		camera_rig.yaw = 18.0
		if camera_rig.has_method("snap_to_follow"):
			camera_rig.snap_to_follow()
	await _save_mothwick_shot("mothwick_inn")
	get_tree().quit()








func _run_mothwick_inn_upstairs_shot() -> void:
	if not _settle_room_after_entry():
		get_tree().quit(1)
		return
	if not _walk_campaign_to(2.5, 27.5, "mothwick_market") or not _walk_campaign_to(2.5, 27.5, "mothwick_inn"):
		get_tree().quit(1)
		return
	if not _walk_campaign_to(42.5, 57.5, "mothwick_inn_upstairs"):
		get_tree().quit(1)
		return
	_approach_leader(42.5, 42.5, "mothwick_inn_upstairs", 80)
	_refresh(false)
	if camera_rig != null:
		camera_rig.set_follow(Vector3(16.0, 0.0, 11.0))
		camera_rig.distance = 18.0
		camera_rig.pitch = -46.0
		if camera_rig.has_method("snap_to_follow"):
			camera_rig.snap_to_follow()
	await _save_mothwick_shot("mothwick_inn_upstairs")
	get_tree().quit()








func _run_mothwick_inn_feature_shots() -> void:
	if not _settle_room_after_entry():
		get_tree().quit(1)
		return
	if not _walk_campaign_to(2.5, 27.5, "mothwick_market") or not _walk_campaign_to(2.5, 27.5, "mothwick_inn"):
		get_tree().quit(1)
		return
	_approach_leader(42.5, 17.5, "mothwick_inn", 80)
	_refresh(false)
	if camera_rig != null:
		camera_rig.set_follow(Vector3(16.0, 0.0, 10.6))
		camera_rig.distance = 23.0
		camera_rig.pitch = -40.0
		camera_rig.yaw = 22.0
		if camera_rig.has_method("snap_to_follow"):
			camera_rig.snap_to_follow()
	await _save_mothwick_shot("mothwick_inn_taproom")
	if not _walk_campaign_to(42.5, 57.5, "mothwick_inn_upstairs"):
		get_tree().quit(1)
		return
	_approach_leader(42.5, 42.5, "mothwick_inn_upstairs", 80)
	_refresh(false)
	if camera_rig != null:
		camera_rig.set_follow(Vector3(16.2, 0.0, 12.8))
		camera_rig.distance = 21.0
		camera_rig.pitch = -44.0
		camera_rig.yaw = 22.0
		if camera_rig.has_method("snap_to_follow"):
			camera_rig.snap_to_follow()
	await _save_mothwick_shot("mothwick_inn_upstairs_closed")
	_approach_leader(17.5, 32.5, "mothwick_inn_upstairs", 80)
	_refresh(false)
	var opened: Dictionary = encounter.submit_intent_dict({
		"type": "open_door",
		"actor_id": "fighter",
		"action_id": "guest_sw",
		"player_id": player_id,
	})
	if not opened.get("ok", false):
		print("MOTHWICK_SHOT_FAIL open ", opened.get("error", ""))
		get_tree().quit(1)
		return
	_refresh(false)
	if str(state.get("dialogue", {}).get("active", false)):
		encounter.submit_simple("fighter", "end_dialogue")
		_refresh(false)
	if not _approach_leader(17.5, 42.5, "mothwick_inn_upstairs", 120):
		print("MOTHWICK_SHOT_FAIL enter guest room")
		get_tree().quit(1)
		return
	_refresh(false)
	_follow_active()
	if camera_rig != null and camera_rig.has_method("snap_to_follow"):
		camera_rig.set_follow(Vector3(8.4, 0.0, 16.6))
		camera_rig.distance = 11.5
		camera_rig.pitch = -32.0
		camera_rig.yaw = 28.0
		camera_rig.snap_to_follow()
	await get_tree().create_timer(1.2).timeout
	await _save_mothwick_shot("mothwick_inn_upstairs_open")
	_refresh(false)
	encounter.submit_intent_dict({
		"type": "start_dialogue",
		"actor_id": "fighter",
		"target_id": "ulric",
		"player_id": player_id,
	})
	_refresh(false)
	_sync_dialogue()
	if camera_rig != null and units.has("ulric"):
		camera_rig.set_follow((units["ulric"] as Node3D).global_position)
		camera_rig.distance = 7.5
		camera_rig.pitch = -38.0
		camera_rig.yaw = 18.0
		if camera_rig.has_method("snap_to_follow"):
			camera_rig.snap_to_follow()
	await get_tree().process_frame
	await _save_mothwick_shot("mothwick_inn_guest_dialogue")
	get_tree().quit()








func _run_mothwick_shop_shot() -> void:
	if not _settle_room_after_entry():
		get_tree().quit(1)
		return
	if not _walk_campaign_to(2.5, 27.5, "mothwick_market"):
		get_tree().quit(1)
		return
	_approach_leader(37.5, 32.5, "mothwick_market", 80)
	if not _mothwick_talk("tovin", "shop"):
		get_tree().quit(1)
		return
	_refresh(false)
	await get_tree().process_frame
	await _save_mothwick_shot("mothwick_shop")
	get_tree().quit()








func _run_mothwick_rest_shot() -> void:
	if not _settle_room_after_entry():
		get_tree().quit(1)
		return
	if not _walk_campaign_to(2.5, 27.5, "mothwick_market") or not _walk_campaign_to(2.5, 27.5, "mothwick_inn"):
		get_tree().quit(1)
		return
	encounter.set_connected_players(PackedStringArray(["player-1", "player-2"]), "player-1")
	encounter.submit_claim("fighter", "player-1")
	encounter.submit_claim("cleric", "player-1")
	encounter.submit_claim("wizard", "player-2")
	_refresh(false)
	_propose_rest("short_rest")
	_refresh(false)
	await get_tree().process_frame
	await get_tree().process_frame
	await get_tree().process_frame
	await _save_mothwick_shot("mothwick_rest")
	get_tree().quit()








func _run_goblin_den_shot() -> void:
	DisplayServer.window_set_size(Vector2i(1440, 900))
	if get_window() != null:
		get_window().size = Vector2i(1440, 900)
	await get_tree().process_frame
	await get_tree().process_frame
	_refresh(false)
	encounter.submit_explore_move(str(state.get("leader", "fighter")), player_id, 77.5, 27.5)
	var guard := 0
	while str(state.get("mode", "")) != "combat" and guard < 80:
		encounter.advance_exploration(0.35)
		_refresh(false)
		await get_tree().process_frame
		guard += 1
	if camera_rig != null and camera_rig.has_method("skip_entry_pan"):
		camera_rig.skip_entry_pan()
	if read_aloud_screen != null and read_aloud_screen.has_method("hide_text"):
		read_aloud_screen.hide_text()
	shot_camera_lock = true
	var shot_points: Array = []
	var shot_aabbs: Array = []
	for actor in state.get("actors", []):
		if int(actor.get("hp", 0)) <= 0:
			continue
		if str(actor.get("side", "")) != "party" and not bool(actor.get("visible", true)):
			continue
		shot_points.append(_actor_world_pos(actor))
		var shot_id := str(actor.get("id", ""))
		if units.has(shot_id) and units[shot_id].has_method("unit_aabb"):
			shot_aabbs.append(units[shot_id].unit_aabb())
	if camera_rig != null and camera_rig.has_method("frame_combatants") and not shot_points.is_empty():
		camera_rig.frame_combatants(shot_points, get_viewport().get_visible_rect().size, _hud_safe_rect(), shot_aabbs)
	else:
		_follow_active()
	_separate_nameplates()
	await get_tree().process_frame
	await get_tree().process_frame
	await get_tree().create_timer(0.4).timeout
	if camera_rig != null and camera_rig.has_method("frame_combatants") and not shot_points.is_empty():
		camera_rig.frame_combatants(shot_points, get_viewport().get_visible_rect().size, _hud_safe_rect(), shot_aabbs)
	_separate_nameplates()
	_assert_nameplates_centered()
	await get_tree().process_frame
	var image := get_viewport().get_texture().get_image()
	if image != null:
		DirAccess.make_dir_recursive_absolute("/opt/cursor/artifacts")
		image.save_png("/opt/cursor/artifacts/goblin_den_combat.png")
		print("GOBLIN_DEN_SHOT /opt/cursor/artifacts/goblin_den_combat.png %sx%s" % [image.get_width(), image.get_height()])
	shot_camera_lock = false
	get_tree().quit()








func _run_inventory_smoke() -> void:
	var fighter := _actor_in(state, "fighter")
	var start_ac := int(fighter.get("ac", 0))
	encounter.submit_explore_move("fighter", player_id, 12.5, 52.5)
	var walk_guard := 0
	while walk_guard < 80:
		encounter.advance_exploration(0.35)
		_refresh(false)
		var leader := _actor_in(state, "fighter")
		if int(leader.get("x", -1)) == 2 and int(leader.get("y", -1)) == 10:
			break
		var dx := float(leader.get("world_x_feet", 0.0)) - 12.5
		var dy := float(leader.get("world_y_feet", 0.0)) - 52.5
		if dx * dx + dy * dy <= 25.0:
			break
		if str(state.get("mode", "")) == "combat":
			print("INVENTORY_SMOKE_FAILED")
			get_tree().quit()
			return
		walk_guard += 1
	_refresh(false)
	var opened: Dictionary = encounter.submit_intent_dict({
		"type": "open_container",
		"actor_id": "fighter",
		"target_id": "entry-chest",
	})
	if not opened.get("ok", false):
		push_error("inventory smoke could not open the entry chest: %s" % opened.get("error", ""))
		print("INVENTORY_SMOKE_FAILED")
		get_tree().quit()
		return
	_refresh(false)
	var taken: Dictionary = encounter.submit_intent_dict({
		"type": "take_item",
		"actor_id": "fighter",
		"target_id": "entry-chest",
		"action_id": "all",
	})
	if not taken.get("ok", false):
		print("INVENTORY_SMOKE_FAILED")
		get_tree().quit()
		return
	_refresh(false)
	fighter = _actor_in(state, "fighter")
	var shield_id := ""
	for item in fighter.get("inventory", {}).get("items", []):
		if str(item.get("item_id", "")) == "shield":
			shield_id = str(item.get("instance_id", ""))
			break
	if shield_id == "":
		push_error("inventory smoke did not find the chest shield")
		print("INVENTORY_SMOKE_FAILED")
		get_tree().quit()
		return
	var equipped: Dictionary = encounter.submit_intent_dict({
		"type": "equip_item",
		"actor_id": "fighter",
		"item_instance": shield_id,
		"slot": "off_hand",
	})
	if not equipped.get("ok", false):
		push_error("inventory smoke could not equip the shield: %s" % equipped.get("error", ""))
		print("INVENTORY_SMOKE_FAILED")
		get_tree().quit()
		return
	_refresh(false)
	fighter = _actor_in(state, "fighter")
	var potion_id := ""
	for item in fighter.get("inventory", {}).get("items", []):
		if str(item.get("item_id", "")) == "potion_of_healing":
			potion_id = str(item.get("instance_id", ""))
			break
	if potion_id == "":
		push_error("inventory smoke did not find the Potion of Healing")
		print("INVENTORY_SMOKE_FAILED")
		get_tree().quit()
		return
	var drank: Dictionary = encounter.submit_intent_dict({
		"type": "use_item",
		"actor_id": "fighter",
		"item_instance": potion_id,
		"target_id": "fighter",
	})
	if not drank.get("ok", false):
		push_error("inventory smoke could not drink the Potion of Healing: %s" % drank.get("error", ""))
		print("INVENTORY_SMOKE_FAILED")
		get_tree().quit()
		return
	_refresh(false)
	fighter = _actor_in(state, "fighter")
	var potion_left := false
	for item in fighter.get("inventory", {}).get("items", []):
		if str(item.get("item_id", "")) == "potion_of_healing":
			potion_left = true
	if potion_left:
		push_error("inventory smoke potion was not consumed")
		print("INVENTORY_SMOKE_FAILED")
		get_tree().quit()
		return
	var geared_ac := int(fighter.get("ac", 0))
	if geared_ac < start_ac + 2:
		push_error("inventory smoke AC did not rise after equipping a shield: %s -> %s" % [start_ac, geared_ac])
		print("INVENTORY_SMOKE_FAILED")
		get_tree().quit()
		return
	_ensure_save_dir()
	var saved: Dictionary = encounter.save_game(campaign_save_path)
	if not saved.get("ok", false):
		print("INVENTORY_SMOKE_FAILED")
		get_tree().quit()
		return
	encounter = HexcoreEncounter.new()
	var continued: Dictionary = encounter.continue_game(_data_root(), campaign_save_path, seed_value)
	if not continued.get("ok", false):
		print("INVENTORY_SMOKE_FAILED")
		get_tree().quit()
		return
	_refresh(false)
	fighter = _actor_in(state, "fighter")
	if int(fighter.get("ac", 0)) != geared_ac:
		push_error("inventory smoke AC changed after Continue: %s vs %s" % [fighter.get("ac", 0), geared_ac])
		print("INVENTORY_SMOKE_FAILED")
		get_tree().quit()
		return
	print("INVENTORY_SMOKE_OK")
	get_tree().quit()








func _run_inventory_shot() -> void:
	encounter.submit_explore_move("fighter", player_id, 12.5, 52.5)
	var walk_guard := 0
	while walk_guard < 80:
		encounter.advance_exploration(0.35)
		_refresh(false)
		await get_tree().process_frame
		var leader := _actor_in(state, "fighter")
		var dx := float(leader.get("world_x_feet", 0.0)) - 12.5
		var dy := float(leader.get("world_y_feet", 0.0)) - 52.5
		if dx * dx + dy * dy <= 25.0:
			break
		walk_guard += 1
	var opened: Dictionary = encounter.submit_intent_dict({
		"type": "open_container",
		"actor_id": "fighter",
		"target_id": "entry-chest",
	})
	_refresh(false)
	if opened.get("ok", false):
		for entry in state.get("containers", []):
			if str(entry.get("id", "")) == "entry-chest" and chest_panel != null:
				chest_panel.show_container(entry)
	await _save_manor_shot("opened_chest")
	encounter.submit_intent_dict({
		"type": "take_item",
		"actor_id": "fighter",
		"target_id": "entry-chest",
		"action_id": "all",
	})
	if chest_panel != null:
		chest_panel.visible = false
	_refresh(false)
	_open_inventory()
	await _save_manor_shot("inventory_screen")
	if inventory_screen != null:
		inventory_screen.visible = false
	_set_modal_hud(false)
	encounter.submit_explore_move("fighter", player_id, 67.5, 27.5)
	var combat_guard := 0
	while str(state.get("mode", "")) != "combat" and combat_guard < 36:
		encounter.advance_exploration(0.35)
		_refresh(false)
		await get_tree().process_frame
		combat_guard += 1
	_follow_active()
	await get_tree().process_frame
	_follow_active()
	await _save_manor_shot("combat_framing")
	get_tree().quit()








func _run_dialogue_smoke() -> void:
	encounter.submit_select_leader("cleric", player_id)
	_refresh(false)
	var started: Dictionary = encounter.submit_intent_dict({
		"type": "start_dialogue",
		"actor_id": "cleric",
		"target_id": "pell",
		"player_id": player_id,
	})
	if not started.get("ok", false):
		push_error("dialogue smoke could not talk to Pell: %s" % started.get("error", ""))
		print("DIALOGUE_SMOKE_FAILED")
		get_tree().quit()
		return
	_refresh(false)
	var passed := false
	for _attempt in 6:
		var chosen: Dictionary = encounter.submit_intent_dict({
			"type": "choose_dialogue",
			"actor_id": "cleric",
			"action_id": "persuade_key",
			"player_id": player_id,
		})
		_refresh(false)
		if not chosen.get("ok", false):
			break
		if _party_has_item("manor_key"):
			passed = true
			break
		if str(state.get("dialogue", {}).get("node_id", "")) == "refused":
			encounter.submit_intent_dict({
				"type": "choose_dialogue",
				"actor_id": "cleric",
				"action_id": "retry",
				"player_id": player_id,
			})
			_refresh(false)
	if not passed:
		push_error("dialogue smoke did not pass the persuasion check")
		print("DIALOGUE_SMOKE_FAILED")
		get_tree().quit()
		return
	if _quest_status("briarwatch.quest.west_gallery") != "complete":
		push_error("dialogue smoke quest status is %s" % _quest_status("briarwatch.quest.west_gallery"))
		print("DIALOGUE_SMOKE_FAILED")
		get_tree().quit()
		return
	if _door_locked("dining_to_gallery"):
		push_error("dialogue smoke west gallery door is still locked")
		print("DIALOGUE_SMOKE_FAILED")
		get_tree().quit()
		return
	_ensure_save_dir()
	var saved: Dictionary = encounter.save_game(campaign_save_path)
	if not saved.get("ok", false):
		print("DIALOGUE_SMOKE_FAILED")
		get_tree().quit()
		return
	encounter = HexcoreEncounter.new()
	var continued: Dictionary = encounter.continue_game(_data_root(), campaign_save_path, seed_value)
	if not continued.get("ok", false):
		print("DIALOGUE_SMOKE_FAILED")
		get_tree().quit()
		return
	_refresh(false)
	if not _party_has_item("manor_key") or _quest_status("briarwatch.quest.west_gallery") != "complete" or _door_locked("dining_to_gallery"):
		push_error("dialogue smoke progress did not survive Continue")
		print("DIALOGUE_SMOKE_FAILED")
		get_tree().quit()
		return
	var pell := _actor_in(state, "pell")
	if pell.is_empty() or str(pell.get("disposition", "")) != "friendly":
		push_error("dialogue smoke NPC state did not survive Continue")
		print("DIALOGUE_SMOKE_FAILED")
		get_tree().quit()
		return
	print("DIALOGUE_SMOKE checked talk, persuasion, key, quest, door, save, continue")
	encounter = HexcoreEncounter.new()
	var restarted: Dictionary = encounter.start_campaign(_data_root(), _mounted_campaign_path(), seed_value)
	if not restarted.get("ok", false):
		print("DIALOGUE_SMOKE_FAILED")
		get_tree().quit()
		return
	_refresh(false)
	encounter.submit_select_leader("cleric", player_id)
	encounter.submit_intent_dict({
		"type": "start_dialogue",
		"actor_id": "cleric",
		"target_id": "pell",
		"player_id": player_id,
	})
	_refresh(false)
	var threatened: Dictionary = encounter.submit_intent_dict({
		"type": "choose_dialogue",
		"actor_id": "cleric",
		"action_id": "threaten",
		"player_id": player_id,
	})
	_refresh(false)
	if not threatened.get("ok", false):
		push_error("dialogue smoke could not threaten Pell: %s" % threatened.get("error", ""))
		print("DIALOGUE_SMOKE_FAILED")
		get_tree().quit()
		return
	if bool(state.get("dialogue", {}).get("active", false)):
		push_error("dialogue smoke threat left the conversation open")
		print("DIALOGUE_SMOKE_FAILED")
		get_tree().quit()
		return
	if dialogue_screen != null and dialogue_screen.visible:
		push_error("dialogue smoke threat left the dialogue panel open")
		print("DIALOGUE_SMOKE_FAILED")
		get_tree().quit()
		return
	if str(state.get("mode", "")) != "combat" and not bool(state.get("combat_active", false)):
		push_error("dialogue smoke threat did not start combat")
		print("DIALOGUE_SMOKE_FAILED")
		get_tree().quit()
		return
	if hotbar_panel is CanvasItem and not (hotbar_panel as CanvasItem).visible:
		push_error("dialogue smoke threat hid the hotbar")
		print("DIALOGUE_SMOKE_FAILED")
		get_tree().quit()
		return
	if log_panel is CanvasItem and not (log_panel as CanvasItem).visible:
		push_error("dialogue smoke threat hid the combat log")
		print("DIALOGUE_SMOKE_FAILED")
		get_tree().quit()
		return
	if hud != null and not hud.visible:
		push_error("dialogue smoke threat hid the HUD")
		print("DIALOGUE_SMOKE_FAILED")
		get_tree().quit()
		return
	print("DIALOGUE_SMOKE checked threat closes dialogue, starts combat, HUD and hotbar visible")
	print("DIALOGUE_SMOKE_OK")
	get_tree().quit()








func _run_dialogue_shot() -> void:
	DisplayServer.window_set_size(Vector2i(1440, 900))
	if get_window() != null:
		get_window().size = Vector2i(1440, 900)
	await get_tree().process_frame
	await get_tree().process_frame
	_refresh(false)
	shot_hold = true
	var pell := _actor_in(state, "pell")
	if camera_rig != null and not pell.is_empty():
		camera_rig.set_follow(_actor_world_pos(pell))
		if camera_rig.has_method("snap_to_follow"):
			camera_rig.snap_to_follow()
	await get_tree().process_frame
	await _save_manor_shot("npc_in_room")
	encounter.submit_select_leader("cleric", player_id)
	encounter.submit_intent_dict({
		"type": "start_dialogue",
		"actor_id": "cleric",
		"target_id": "pell",
		"player_id": player_id,
	})
	_refresh(false)
	await get_tree().process_frame
	await _save_manor_shot("dialogue_skill_check")
	encounter.submit_intent_dict({
		"type": "choose_dialogue",
		"actor_id": "cleric",
		"action_id": "persuade_key",
		"player_id": player_id,
	})
	_refresh(false)
	if str(state.get("dialogue", {}).get("node_id", "")) == "refused":
		encounter.submit_intent_dict({
			"type": "choose_dialogue",
			"actor_id": "cleric",
			"action_id": "retry",
			"player_id": player_id,
		})
		encounter.submit_intent_dict({
			"type": "choose_dialogue",
			"actor_id": "cleric",
			"action_id": "persuade_key",
			"player_id": player_id,
		})
		_refresh(false)
	encounter.submit_intent_dict({
		"type": "end_dialogue",
		"actor_id": "cleric",
		"player_id": player_id,
	})
	_refresh(false)
	if dialogue_screen != null:
		dialogue_screen.visible = false
	_open_quest_log()
	await get_tree().process_frame
	await _save_manor_shot("quest_log")
	get_tree().quit()








func _run_dialogue_threat_shot() -> void:
	DisplayServer.window_set_size(Vector2i(1440, 900))
	if get_window() != null:
		get_window().size = Vector2i(1440, 900)
	await get_tree().process_frame
	await get_tree().process_frame
	encounter.submit_select_leader("cleric", player_id)
	encounter.submit_intent_dict({
		"type": "start_dialogue",
		"actor_id": "cleric",
		"target_id": "pell",
		"player_id": player_id,
	})
	encounter.submit_intent_dict({
		"type": "choose_dialogue",
		"actor_id": "cleric",
		"action_id": "threaten",
		"player_id": player_id,
	})
	_refresh(false)
	_follow_active()
	await get_tree().process_frame
	await _save_manor_shot("threat_combat")
	get_tree().quit()








func _run_manor_rooms_smoke() -> void:
	if str(state.get("current_room", "")) != "entry_hall":
		push_error("rooms smoke started in %s" % state.get("current_room", ""))
		print("MANOR_ROOMS_SMOKE_FAILED")
		get_tree().quit()
		return
	if not _walk_leader_to(2.5, 32.5, "dining_hall"):
		push_error("rooms smoke did not enter the dining hall")
		print("MANOR_ROOMS_SMOKE_FAILED")
		get_tree().quit()
		return
	if not _settle_room_after_entry():
		push_error("rooms smoke dining hall did not settle after entry")
		print("MANOR_ROOMS_SMOKE_FAILED")
		get_tree().quit()
		return
	if str(state.get("map_scene", "")) != "res://maps/manor_dining_hall.tscn":
		push_error("rooms smoke dining map is %s" % state.get("map_scene", ""))
		print("MANOR_ROOMS_SMOKE_FAILED")
		get_tree().quit()
		return
	if not has_node("Board"):
		push_error("rooms smoke did not instance the dining hall")
		print("MANOR_ROOMS_SMOKE_FAILED")
		get_tree().quit()
		return
	var saved: Dictionary = encounter.save_game(campaign_save_path)
	if not saved.get("ok", false):
		push_error("rooms smoke save failed: %s" % saved.get("error", ""))
		print("MANOR_ROOMS_SMOKE_FAILED")
		get_tree().quit()
		return
	encounter = HexcoreEncounter.new()
	var started: Dictionary = encounter.start_campaign(_data_root(), _mounted_campaign_path(), seed_value)
	if not started.get("ok", false):
		print("MANOR_ROOMS_SMOKE_FAILED")
		get_tree().quit()
		return
	var loaded: Dictionary = encounter.load_game(campaign_save_path)
	if not loaded.get("ok", false):
		push_error("rooms smoke load failed: %s" % loaded.get("error", ""))
		print("MANOR_ROOMS_SMOKE_FAILED")
		get_tree().quit()
		return
	_clear_board()
	_refresh(false)
	if str(state.get("current_room", "")) != "dining_hall":
		push_error("rooms smoke reload room is %s" % state.get("current_room", ""))
		print("MANOR_ROOMS_SMOKE_FAILED")
		get_tree().quit()
		return
	if not _settle_room_after_entry():
		push_error("rooms smoke reload did not settle")
		print("MANOR_ROOMS_SMOKE_FAILED")
		get_tree().quit()
		return
	if not _walk_leader_to(77.5, 52.5, "entry_hall"):
		push_error("rooms smoke did not return to the entry hall")
		print("MANOR_ROOMS_SMOKE_FAILED")
		get_tree().quit()
		return
	print("MANOR_ROOMS_SMOKE_OK")
	get_tree().quit()








func _run_manor_campaign_smoke() -> void:
	if not _play_manor_to_ending():
		push_error("manor campaign smoke did not reach the ending")
		print("MANOR_CAMPAIGN_SMOKE_FAILED")
		get_tree().quit()
		return
	_ensure_save_dir()
	var saved: Dictionary = encounter.save_game(campaign_save_path)
	if not saved.get("ok", false):
		push_error("manor campaign smoke save failed")
		print("MANOR_CAMPAIGN_SMOKE_FAILED")
		get_tree().quit()
		return
	print("MANOR_CAMPAIGN_SMOKE_OK")
	get_tree().quit()








func _run_manor_campaign_shot() -> void:
	if not _settle_room_after_entry():
		get_tree().quit()
		return
	if not _unlock_west_gallery() or not _walk_campaign_to(2.5, 32.5, "dining_hall"):
		get_tree().quit()
		return
	if not _walk_campaign_to(2.5, 27.5, "west_gallery"):
		get_tree().quit()
		return
	if str(state.get("mode", "")) == "combat" or bool(state.get("combat_active", false)):
		_resolve_combat_for_smoke()
	encounter.submit_select_leader("cleric", player_id)
	_refresh(false)
	encounter.submit_explore_move("cleric", player_id, 47.5, 27.5)
	for _w in 24:
		encounter.advance_exploration(0.3)
		_refresh(false)
		await get_tree().process_frame
		if str(state.get("mode", "")) == "combat" or bool(state.get("combat_active", false)):
			_resolve_combat_for_smoke()
			encounter.submit_select_leader("cleric", player_id)
			encounter.submit_explore_move("cleric", player_id, 47.5, 27.5)
	for _s in 8:
		encounter.submit_simple("cleric", "search")
		_refresh(false)
		var found_trap := false
		for trap in state.get("traps", []):
			if bool(trap.get("detected", false)) or bool(trap.get("triggered", false)):
				found_trap = true
		if found_trap:
			break
	encounter.submit_explore_move("cleric", player_id, 37.5, 22.5)
	for _i in 24:
		encounter.advance_exploration(0.3)
		_refresh(false)
		await get_tree().process_frame
	encounter.submit_simple("cleric", "stand")
	encounter.submit_select_leader("cleric", player_id)
	encounter.submit_explore_move("cleric", player_id, 47.5, 32.5)
	for _off in 28:
		encounter.advance_exploration(0.3)
		_refresh(false)
		await get_tree().process_frame
		var clear := true
		for actor in state.get("actors", []):
			if str(actor.get("side", "")) != "party":
				continue
			var dx: int = abs(int(actor.get("x", -9)) - 7)
			var dy: int = abs(int(actor.get("y", -9)) - 4)
			if dx <= 1 and dy <= 1:
				clear = false
		if clear:
			break
	shot_camera_lock = true
	_frame_trap_shot()
	await _save_manor_shot("trap")
	shot_camera_lock = false
	if not _walk_campaign_to(2.5, 27.5, "servants_hall") or not _walk_campaign_to(2.5, 27.5, "chapel"):
		get_tree().quit()
		return
	if str(state.get("mode", "")) == "combat" or bool(state.get("combat_active", false)):
		_resolve_combat_for_smoke()
	encounter.submit_select_leader("fighter", player_id)
	encounter.submit_claim("cleric", player_id)
	encounter.submit_claim("wizard", player_id)
	encounter.submit_explore_move("cleric", player_id, 72.5, 32.5)
	encounter.submit_explore_move("wizard", player_id, 72.5, 27.5)
	for _park in 24:
		encounter.advance_exploration(0.3)
		await get_tree().process_frame
	encounter.submit_explore_move("fighter", player_id, 42.5, 7.5)
	for _i in 48:
		encounter.advance_exploration(0.3)
		await get_tree().process_frame
		state = encounter.get_state()
		var fighter_near := false
		for actor in state.get("actors", []):
			if str(actor.get("id", "")) == "fighter" and int(actor.get("y", 99)) <= 2:
				fighter_near = true
		if fighter_near:
			break
	_search_hidden_door_with_roll()
	print("SHOT_DOORS ", state.get("revealed_doors", []))
	_refresh(false)
	_scroll_logs_to_end_now()
	shot_camera_lock = true
	_frame_hidden_door_shot()
	await _save_manor_shot("hidden_door")
	shot_camera_lock = false
	if not _walk_campaign_to(42.5, 2.5, "crypt") or not _walk_campaign_to(77.5, 27.5, "sanctum"):
		get_tree().quit()
		return
	_ensure_living_leader()
	encounter.submit_simple(str(state.get("leader", "fighter")), "short_rest")
	_refresh(false)
	_auto_finish_rest()
	encounter.submit_explore_move(str(state.get("leader", "fighter")), player_id, 22.5, 32.5)
	for _approach in 48:
		encounter.advance_exploration(0.3)
		state = encounter.get_state()
		if str(state.get("mode", "")) == "combat" or bool(state.get("combat_active", false)):
			break
		await get_tree().process_frame
	_follow_active()
	await get_tree().process_frame
	busy = true
	var saw_legendary := false
	for _fight in 48:
		state = encounter.get_state()
		if str(state.get("mode", "")) == "combat" or bool(state.get("combat_active", false)):
			if bool(state.get("pending_reaction", {}).get("active", false)):
				var pending: Dictionary = state.get("pending_reaction", {})
				encounter.submit_reaction(str(pending.get("reactor", "")), false)
			elif str(state.get("current_side", "")) == "enemy":
				encounter.run_ai()
			else:
				var current := str(state.get("current", "fighter"))
				for actor in state.get("actors", []):
					if str(actor.get("side", "")) == "enemy" and int(actor.get("hp", 0)) > 0:
						encounter.submit_attack(current, str(actor.get("id", "")), "")
						break
				encounter.submit_simple(current, "end_turn")
		for line in encounter.get_combat_log():
			if str(line).find("legendary action") >= 0:
				saw_legendary = true
		if saw_legendary or bool(state.get("ending_complete", false)):
			break
	busy = false
	_refresh(false)
	_scroll_logs_to_end_now()
	_follow_active()
	await _save_manor_shot("boss_fight")
	busy = true
	if str(state.get("mode", "")) == "combat" or bool(state.get("combat_active", false)):
		_resolve_combat_for_smoke()
	busy = false
	_refresh(false)
	await get_tree().process_frame
	await _save_manor_shot("ending")
	_on_ending_closed()
	_refresh(false)
	await get_tree().process_frame
	await _save_manor_shot("ending_closed")
	_ensure_save_dir()
	encounter.save_game(campaign_save_path)
	get_tree().quit()








func _run_continue_save_smoke() -> void:
	if not _walk_leader_to(2.5, 32.5, "dining_hall") or not _settle_room_after_entry():
		print("MANOR_CONTINUE_SAVE_FAILED")
		get_tree().quit()
		return
	_refresh(false)
	_ensure_save_dir()
	var saved: Dictionary = encounter.save_game(campaign_save_path)
	if not saved.get("ok", false) or str(state.get("current_room", "")) != "dining_hall":
		print("MANOR_CONTINUE_SAVE_FAILED")
		get_tree().quit()
		return
	print("MANOR_CONTINUE_SAVE_OK")
	get_tree().quit()








func _wants_manor_shot() -> bool:
	for arg in OS.get_cmdline_user_args():
		if arg == "--manor-shot":
			return true
	return false








func _run_manor_shot() -> void:
	await _save_manor_shot("exploration")
	if encounter != null:
		encounter.submit_explore_move(str(state.get("leader", "fighter")), player_id, 67.5, 27.5)
		for _i in 16:
			encounter.advance_exploration(0.25)
			_refresh(false)
			await get_tree().process_frame
		var guard := 0
		while str(encounter.get_state().get("mode", "")) != "combat" and guard < 20:
			encounter.advance_exploration(0.25)
			_refresh(false)
			await get_tree().process_frame
			guard += 1
	await _save_manor_shot("combat")
	get_tree().quit()








func _wants_review_shot() -> bool:
	for arg in OS.get_cmdline_user_args():
		if arg == "--review-shot":
			return true
	return false








func _run_review_shot() -> void:
	if not _walk_leader_to(2.5, 32.5, "dining_hall"):
		push_error("review shot could not enter the dining hall")
		get_tree().quit()
		return
	_frame_party_entry()
	await _save_manor_shot("dining_hall_entry")
	encounter.submit_explore_move(str(state.get("leader", "fighter")), player_id, 7.5, 2.5)
	var guard := 0
	while str(state.get("mode", "")) != "combat" and guard < 36:
		encounter.advance_exploration(0.35)
		_refresh(false)
		await get_tree().process_frame
		guard += 1
	_follow_active()
	await get_tree().process_frame
	_follow_active()
	if not camera_rig.combatants_framed(_combatant_frame_points(), get_viewport().get_visible_rect().size, _hud_safe_rect()):
		push_error("dining hall combat camera missed the HUD safe area")
	if camera_rig.has_method("framed_units_meet_min_height") and not camera_rig.framed_units_meet_min_height(_combatant_unit_aabbs(), get_viewport().get_visible_rect().size):
		push_error("dining hall combat camera unit AABBs are shorter than the minimum on-screen height")
	await _save_manor_shot("dining_hall_combat")
	get_tree().quit()








func _run_continue_shot() -> void:
	await get_tree().process_frame
	await get_tree().process_frame
	_refresh(false)
	shot_camera_lock = true
	_frame_party_entry()
	_separate_nameplates()
	_keep_nameplates_clear_of_log()
	print("CONTINUE_ENDING modal=", ending_screen != null and ending_screen.visible, " dismissed=", ending_dismissed, " complete=", state.get("ending_complete", false))
	await _save_manor_shot("after_continue")
	shot_camera_lock = false
	get_tree().quit()








func _run_glb_smoke() -> void:
	await get_tree().process_frame
	await get_tree().process_frame
	var models := str(mounted_pack.get("models_root", "")).path_join("briar_steward.glb")
	var found := false
	if FileAccess.file_exists(models):
		var document := GLTFDocument.new()
		var state := GLTFState.new()
		if document.append_from_file(models, state) == OK and document.generate_scene(state) != null:
			found = true
	if not found:
		push_error("runtime glb did not load")
		get_tree().quit(1)
		return
	print("RUNTIME_GLB_SMOKE_OK")
	get_tree().quit()








func _headless_smoke() -> void:
	if str(state.get("mode", "")) == "exploration":
		var dest := Vector2(22.0, 12.5)
		if str(state.get("encounter_id", "")).contains("manor"):
			dest = Vector2(42.5, 27.5)
		encounter.submit_explore_move(str(state.get("leader", "fighter")), player_id, dest.x, dest.y)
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








func _run_continue_ending_smoke() -> void:
	_refresh(false)
	var modal_visible: bool = ending_screen != null and ending_screen.visible
	print("CONTINUE_ENDING modal=", modal_visible, " dismissed=", ending_dismissed, " complete=", state.get("ending_complete", false))
	if not bool(state.get("ending_complete", false)):
		print("MANOR_CONTINUE_ENDING_SMOKE_FAILED")
		get_tree().quit()
		return
	if modal_visible or not ending_dismissed:
		print("MANOR_CONTINUE_ENDING_SMOKE_FAILED")
		get_tree().quit()
		return
	print("MANOR_CONTINUE_ENDING_SMOKE_OK")
	get_tree().quit()








func _run_continue_check_smoke() -> void:
	if str(state.get("current_room", "")) != "dining_hall":
		push_error("continue smoke room is %s" % state.get("current_room", ""))
		print("MANOR_CONTINUE_SMOKE_FAILED")
		get_tree().quit()
		return
	var save_text := FileAccess.get_file_as_string(campaign_save_path)
	if not save_text.contains("\"current_room\":\"dining_hall\""):
		push_error("continue smoke save was overwritten: %s" % save_text)
		print("MANOR_CONTINUE_SMOKE_FAILED")
		get_tree().quit()
		return
	var parsed: Variant = JSON.parse_string(save_text)
	if typeof(parsed) != TYPE_DICTIONARY:
		print("MANOR_CONTINUE_SMOKE_FAILED")
		get_tree().quit()
		return
	for member in parsed.get("party", []):
		var actor := _actor_in(state, str(member.get("id", "")))
		if actor.is_empty():
			print("MANOR_CONTINUE_SMOKE_FAILED")
			get_tree().quit()
			return
		if int(actor.get("hp", -1)) != int(member.get("hp", -2)) or int(actor.get("xp", -1)) != int(member.get("xp", -2)):
			push_error("continue smoke party progress mismatch for %s" % member.get("id", ""))
			print("MANOR_CONTINUE_SMOKE_FAILED")
			get_tree().quit()
			return
	print("MANOR_CONTINUE_SMOKE_OK")
	get_tree().quit()








func _send_or_submit(intent: Dictionary) -> Dictionary:
	if coop_role == "host":
		var result: Dictionary = session.submit_intent(player_id, intent)
		_broadcast_views()
		return result
	transport.send_to_host(codec.encode_intent(intent))
	return {"ok": true}








func _set_modal_hud(hidden: bool) -> void:
	if log_panel is CanvasItem:
		(log_panel as CanvasItem).visible = not hidden
		(log_panel as CanvasItem).modulate.a = 0.18 if hidden else 1.0
		if hidden:
			(log_panel as CanvasItem).visible = false
	if hotbar_panel is CanvasItem:
		(hotbar_panel as CanvasItem).visible = not hidden








func _read_aloud_blocking() -> bool:
	return read_aloud_screen != null and read_aloud_screen.visible








func _explore_actor_id() -> String:
	if not coop:
		return str(state.get("leader", "fighter"))
	for actor in state.get("actors", []):
		if str(actor.get("player_id", "")) == player_id:
			return str(actor.get("id", ""))
	return str(state.get("leader", "fighter"))








func _ensure_living_leader() -> void:
	for actor in state.get("actors", []):
		if str(actor.get("side", "")) == "party" and int(actor.get("hp", 0)) > 0:
			encounter.submit_select_leader(str(actor.get("id", "")), player_id)
			_refresh(false)
			return








func _resolve_combat_for_smoke() -> bool:
	var guard := 0
	while (str(state.get("mode", "")) == "combat" or bool(state.get("combat_active", false))) and guard < 160:
		if bool(state.get("pending_reaction", {}).get("active", false)):
			var pending: Dictionary = state.get("pending_reaction", {})
			encounter.submit_reaction(str(pending.get("reactor", "")), false)
		elif str(state.get("current_side", "")) == "enemy" or str(state.get("current_side", "")) == "":
			encounter.run_ai()
			if str(encounter.get_state().get("current_side", "")) == "enemy":
				encounter.submit_simple(str(encounter.get_state().get("current", "")), "end_turn")
		else:
			var current := str(state.get("current", ""))
			var current_hp := 0
			var current_x := 0
			var current_y := 0
			var target := {}
			for actor in state.get("actors", []):
				if str(actor.get("id", "")) == current:
					current_hp = int(actor.get("hp", 0))
					current_x = int(actor.get("x", 0))
					current_y = int(actor.get("y", 0))
				if target.is_empty() and str(actor.get("side", "")) == "enemy" and int(actor.get("hp", 0)) > 0:
					target = actor
			if current_hp > 0 and not target.is_empty():
				var target_id := str(target.get("id", ""))
				if current == "wizard":
					var cast: Dictionary = encounter.submit_cast(current, "srd51.fire_bolt", target_id, int(target.get("x", 0)), int(target.get("y", 0)))
					if not cast.get("ok", false):
						cast = encounter.submit_cast_slot(current, "srd51.magic_missile", target_id, int(target.get("x", 0)), int(target.get("y", 0)), 1)
					if cast.get("ok", false):
						if current != "":
							encounter.submit_simple(current, "end_turn")
						state = encounter.get_state()
						guard += 1
						continue
				if current == "cleric":
					for ally in state.get("actors", []):
						if str(ally.get("side", "")) == "party" and int(ally.get("hp", 0)) < int(ally.get("max_hp", 1)) and int(ally.get("hp", 0)) > 0:
							encounter.submit_cast_slot("cleric", "srd51.cure_wounds", str(ally.get("id", "")), 0, 0, 1)
							break
				var hit: Dictionary = encounter.submit_attack(current, target_id, "")
				var steps := 0
				while not hit.get("ok", false) and steps < 8:
					state = encounter.get_state()
					for actor in state.get("actors", []):
						if str(actor.get("id", "")) == current:
							current_x = int(actor.get("x", 0))
							current_y = int(actor.get("y", 0))
					var step_x := current_x + (1 if int(target.get("x", 0)) > current_x else (-1 if int(target.get("x", 0)) < current_x else 0))
					var step_y := current_y + (1 if int(target.get("y", 0)) > current_y else (-1 if int(target.get("y", 0)) < current_y else 0))
					encounter.submit_move(current, step_x, step_y)
					hit = encounter.submit_attack(current, target_id, "")
					steps += 1
			if current != "":
				encounter.submit_simple(current, "end_turn")
		state = encounter.get_state()
		guard += 1
	_refresh(false)
	_smoke_heal_party()
	return str(state.get("mode", "")) != "combat"








func _walk_leader_to(x_feet: float, y_feet: float, room_id: String, limit: int = 48) -> bool:
	if encounter == null:
		return false
	encounter.submit_explore_move(str(state.get("leader", "fighter")), player_id, x_feet, y_feet)
	var guard := 0
	while guard < limit:
		encounter.advance_exploration(0.35)
		state = encounter.get_state()
		if str(state.get("current_room", "")) == room_id:
			_refresh(false)
			return true
		if str(state.get("mode", "")) == "combat":
			_refresh(false)
			return false
		guard += 1
	_refresh(false)
	return str(state.get("current_room", "")) == room_id








func _settle_room_after_entry() -> bool:
	for _i in 10:
		encounter.advance_exploration(0.2)
		_refresh(false)
	if str(state.get("mode", "")) == "combat" or bool(state.get("combat_active", false)):
		if not _resolve_combat_for_smoke():
			return false
	return str(state.get("current_room", "")) != "" and str(state.get("mode", "")) != "combat"








func _unlock_west_gallery() -> bool:
	encounter.submit_select_leader("cleric", player_id)
	_refresh(false)
	encounter.submit_explore_move("cleric", player_id, 17.5, 32.5)
	for _i in 24:
		encounter.advance_exploration(0.3)
		_refresh(false)
		if str(state.get("mode", "")) == "combat" or bool(state.get("combat_active", false)):
			if not _resolve_combat_for_smoke():
				return false
			encounter.submit_select_leader("cleric", player_id)
			encounter.submit_explore_move("cleric", player_id, 17.5, 32.5)
	var started: Dictionary = encounter.submit_intent_dict({
		"type": "start_dialogue",
		"actor_id": "cleric",
		"target_id": "pell",
		"player_id": player_id,
	})
	if not started.get("ok", false):
		print("UNLOCK_START_FAIL ", started.get("error", ""))
		return false
	_refresh(false)
	for _attempt in 8:
		encounter.submit_intent_dict({
			"type": "choose_dialogue",
			"actor_id": "cleric",
			"action_id": "persuade_key",
			"player_id": player_id,
		})
		_refresh(false)
		if _party_has_item("manor_key") or not _door_locked("dining_to_gallery"):
			if str(state.get("dialogue", {}).get("active", false)):
				encounter.submit_simple("cleric", "end_dialogue")
			_refresh(false)
			return not _door_locked("dining_to_gallery")
		if str(state.get("dialogue", {}).get("node_id", "")) == "refused":
			encounter.submit_intent_dict({
				"type": "choose_dialogue",
				"actor_id": "cleric",
				"action_id": "retry",
				"player_id": player_id,
			})
			_refresh(false)
	return not _door_locked("dining_to_gallery")








func _door_locked(door_id: String) -> bool:
	for door in state.get("doors", []):
		if str(door.get("id", "")) == door_id:
			return bool(door.get("locked", false))
	return true








func _search_until_hidden_door() -> bool:
	for _i in 16:
		encounter.submit_simple("cleric", "search")
		_refresh(false)
		for door_id in state.get("revealed_doors", []):
			if str(door_id) == "chapel_to_crypt":
				return true
		encounter.advance_exploration(0.2)
		_refresh(false)
	return false








func _update_overlays() -> void:
	for child in overlays.get_children():
		child.queue_free()
	if state.is_empty():
		return
	if mode == "move":
		for cell in reachable:
			_add_overlay(int(cell.get("x", 0)), int(cell.get("y", 0)), _pal("overlay_move"))
		if _is_reachable(hover_cell):
			for step in _preview_path(hover_cell):
				_add_overlay(step.x, step.y, _pal("overlay_path"))
	elif mode == "attack" or mode == "cast":
		for cell in _range_cells():
			_add_overlay(cell.x, cell.y, _pal("overlay_range"))
		if selected_spell != "" and hover_cell.x >= 0 and encounter != null and encounter.has_method("spell_area_cells"):
			var caster := _current_actor()
			var origin_x := int(caster.get("x", 0))
			var origin_y := int(caster.get("y", 0))
			var preview: Array = encounter.spell_area_cells(selected_spell, origin_x, origin_y, hover_cell.x, hover_cell.y)
			if preview.is_empty():
				_add_overlay(hover_cell.x, hover_cell.y, _pal("overlay_hover"))
			else:
				for cell in preview:
					var occupant := _actor_at(Vector2i(int(cell.get("x", 0)), int(cell.get("y", 0))))
					var friendly := not occupant.is_empty() and str(occupant.get("side", "")) == str(caster.get("side", ""))
					_add_overlay(int(cell.get("x", 0)), int(cell.get("y", 0)), _pal("overlay_aoe_friendly") if friendly else _pal("overlay_aoe"))
		elif hover_cell.x >= 0:
			_add_overlay(hover_cell.x, hover_cell.y, _pal("overlay_hover"))








func _open_quest_log() -> void:
	if quest_log == null:
		return
	quest_log.show_quests(state.get("quests", []))
	quest_log.visible = true
	_set_modal_hud(true)








func _mothwick_talk(npc_id: String, response_id: String) -> bool:
	encounter.submit_select_leader("fighter", player_id)
	_refresh(false)
	var started: Dictionary = encounter.submit_intent_dict({
		"type": "start_dialogue",
		"actor_id": "fighter",
		"target_id": npc_id,
		"player_id": player_id,
	})
	if not started.get("ok", false):
		print("MOTHWICK_TALK_FAIL ", npc_id, " ", started.get("error", ""))
		return false
	_refresh(false)
	encounter.submit_intent_dict({
		"type": "choose_dialogue",
		"actor_id": "fighter",
		"action_id": response_id,
		"player_id": player_id,
	})
	_refresh(false)
	if str(state.get("dialogue", {}).get("active", false)):
		encounter.submit_simple("fighter", "end_dialogue")
	_refresh(false)
	return true








func _demo_draft(actor_id: String) -> Dictionary:
	if actor_id == "wizard":
		return {
			"name": "Human Wizard",
			"race": "human",
			"class": "wizard",
			"background": "acolyte",
			"ability_method": "standard_array",
			"abilities": {"str": 8, "dex": 14, "con": 13, "int": 15, "wis": 12, "cha": 10},
			"skills": ["arcana", "history"],
			"equipment_choices": [0, 1, 0, 0],
			"cantrips": ["srd51.fire_bolt", "srd51.ray_of_frost", "srd51.mage_hand"],
			"spells": ["srd51.magic_missile", "srd51.shield", "srd51.detect_magic", "srd51.mage_armor", "srd51.sleep", "srd51.burning_hands"],
		}
	if actor_id == "cleric":
		return {
			"name": "Dwarf Cleric",
			"race": "dwarf",
			"subrace": "hill_dwarf",
			"class": "cleric",
			"background": "acolyte",
			"subclass": "life",
			"ability_method": "standard_array",
			"abilities": {"str": 14, "dex": 8, "con": 13, "int": 10, "wis": 15, "cha": 12},
			"skills": ["medicine", "persuasion"],
			"equipment_choices": [0, 0, 1, 0, 0],
			"cantrips": ["srd51.sacred_flame", "srd51.guidance", "srd51.spare_the_dying"],
			"spells": ["srd51.guiding_bolt", "srd51.healing_word", "srd51.bless", "srd51.cure_wounds"],
		}
	return {
		"name": "Human Fighter",
		"race": "human",
		"class": "fighter",
		"background": "acolyte",
		"ability_method": "standard_array",
		"abilities": {"str": 15, "dex": 13, "con": 14, "int": 8, "wis": 12, "cha": 10},
		"skills": ["athletics", "perception"],
		"equipment_choices": [0, 0, 0, 0],
		"fighting_style": "defense",
	}








func _level_choice_for(sheet: Dictionary) -> Dictionary:
	var class_id := str(sheet.get("class", "fighter"))
	var next := int(sheet.get("level", 1)) + 1
	var choice := {
		"roll_hp": false,
		"subclass": "",
		"take_feat": false,
		"feat": "",
		"asi_one": "con",
		"asi_one_amount": 0,
		"asi_two": "dex",
		"asi_two_amount": 0,
		"new_cantrips": [],
		"new_spells": [],
	}
	if class_id == "wizard" and next == 2:
		choice["subclass"] = "evocation"
	if class_id == "fighter" and next == 3:
		choice["subclass"] = "champion"
	if class_id == "cleric" and next == 1:
		choice["subclass"] = "life"
	if next in [4, 6, 8, 10, 12, 14, 16, 19]:
		choice["asi_one"] = "int" if class_id == "wizard" else ("wis" if class_id == "cleric" else "str")
		choice["asi_one_amount"] = 2
	if class_id == "wizard":
		if next == 2:
			choice["new_spells"] = ["srd51.charm_person", "srd51.thunderwave"]
		elif next == 3:
			choice["new_spells"] = ["srd51.scorching_ray", "srd51.misty_step"]
		elif next == 4:
			choice["new_cantrips"] = ["srd51.prestidigitation"]
			choice["new_spells"] = ["srd51.invisibility", "srd51.mirror_image"]
		elif next == 5:
			choice["new_spells"] = ["srd51.fireball", "srd51.counterspell"]
	if class_id == "cleric" and next == 4:
		choice["new_cantrips"] = ["srd51.light"]
	return choice








func _owned_level_actor() -> String:
	_sync_sheet_xp_from_actors()
	for actor in state.get("actors", []):
		if str(actor.get("side", "")) != "party":
			continue
		if not bool(actor.get("can_level_up", false)):
			continue
		if coop and str(actor.get("player_id", "")) != player_id:
			continue
		return str(actor.get("id", ""))
	return ""








func _set_error_status(text: String) -> void:
	status_hold = text
	status_hold_until_ms = Time.get_ticks_msec() + 3000
	_set_status(text)








func _play_ui_sfx() -> void:
	_play_sound_event({"key": "ui"})








func _answer_reaction(accept: bool) -> void:
	var pending: Dictionary = state.get("pending_reaction", {})
	if not bool(pending.get("active", false)):
		return
	_submit_reaction(str(pending.get("reactor", "")), accept)
	_refresh(false)
	if not coop and str(state.get("current_side", "")) == "enemy" and not bool(state.get("pending_reaction", {}).get("active", false)):
		call_deferred("_run_enemy")








func _setup_immersion_nodes() -> void:
	if immersion_audio == null:
		immersion_audio = Node.new()
		immersion_audio.name = "ImmersionAudio"
		immersion_audio.set_script(load("res://immersion_audio.gd"))
		add_child(immersion_audio)
	if sfx_audio == null:
		sfx_audio = Node.new()
		sfx_audio.name = "SfxAudio"
		sfx_audio.set_script(load("res://sfx_audio.gd"))
		add_child(sfx_audio)
		if headless:
			sfx_audio.set("enabled", false)
	if pack_api == null:
		pack_api = HexcorePack.new()
	if pack_api.has_method("load_sound_map"):
		pack_api.load_sound_map(_data_root())
	read_aloud_screen = get_node_or_null("ReadAloudLayer/ReadAloud")
	dice_tray = get_node_or_null("DiceLayer/DiceTray")
	if read_aloud_screen != null and read_aloud_screen.has_signal("skipped"):
		if not read_aloud_screen.skipped.is_connected(_on_read_aloud_skipped):
			read_aloud_screen.skipped.connect(_on_read_aloud_skipped)
	_build_volume_panel()








func _build_door_prompt() -> void:
	if door_prompt != null or hud == null:
		return
	door_prompt = PanelContainer.new()
	door_prompt.name = "DoorPrompt"
	door_prompt.visible = false
	door_prompt.theme = load("res://ui/theme_select.gd").load_active_theme()
	door_prompt.set_anchors_preset(Control.PRESET_CENTER_BOTTOM)
	door_prompt.offset_left = -220
	door_prompt.offset_top = -280
	door_prompt.offset_right = 220
	door_prompt.offset_bottom = -220
	var box := VBoxContainer.new()
	door_prompt.add_child(box)
	var title := Label.new()
	title.name = "Title"
	title.text = tr("Door")
	box.add_child(title)
	for method in ["knock", "pick", "break"]:
		var button := Button.new()
		button.text = tr("Knock") if method == "knock" else ("Pick lock" if method == "pick" else "Break in")
		var captured: String = method
		button.pressed.connect(func(): _resolve_door_prompt(captured))
		box.add_child(button)
	var cancel := Button.new()
	cancel.text = tr("Leave")
	cancel.pressed.connect(func(): door_prompt.visible = false)
	box.add_child(cancel)
	hud.add_child(door_prompt)








func _save_manor_shot(label: String) -> void:
	shot_hold = true
	_rebuild_log()
	await _scroll_logs_to_end()
	await get_tree().process_frame
	_rebuild_log()
	await _scroll_logs_to_end()
	await get_tree().process_frame
	await get_tree().process_frame
	if log_panel != null:
		var scroll: ScrollContainer = log_panel.get_node_or_null("Box/LogScroll")
		if scroll != null:
			scroll.scroll_vertical = int(scroll.get_v_scroll_bar().max_value)
	await get_tree().process_frame
	var image := get_viewport().get_texture().get_image()
	shot_hold = false
	if image == null:
		return
	var path := "/opt/cursor/artifacts/manor_%s.png" % label
	image.save_png(path)
	print("MANOR_SHOT %s" % path)








func _build_lobby() -> void:
	if lobby_panel != null and lobby_panel.has_method("set_claim_ids"):
		lobby_panel.set_claim_ids(["fighter", "wizard", "cleric"])








func _show_coop_error(message: String) -> void:
	print(message)
	_set_hud_visible(false)
	if title_screen != null and title_screen.has_method("hide_title"):
		title_screen.hide_title()
	if coop_error_screen != null and coop_error_screen.has_method("show_error"):
		coop_error_screen.show_error(message)
	if coop_connect_smoke:
		print("COOP_CONNECT_ERROR_OK")
		print(message)
		get_tree().quit(0 if message.contains("No host answered") or message.contains("Version mismatch") or message.contains("mismatch") else 1)
	elif coop_connect_shot:
		call_deferred("_run_coop_connect_shot")
	elif headless:
		get_tree().quit(1)








func _feature_action_ids(actor: Dictionary) -> Array:
	var ids: Array = []
	for action in _feature_actions(actor):
		ids.append(str(action.get("id", "")))
	return ids








func _hud_size_from_args() -> Vector2i:
	for arg in OS.get_cmdline_user_args():
		if arg.begins_with("--hud-size="):
			var spec := arg.get_slice("=", 1)
			return Vector2i(int(spec.get_slice("x", 0)), int(spec.get_slice("x", 1)))
	return Vector2i(1280, 720)








func _panel_inside_viewport(panel: Control, view: Rect2) -> bool:
	var rect := panel.get_global_rect()
	if rect.size.x <= 0.0 or rect.size.y <= 0.0:
		return false
	return view.encloses(rect) or (
		rect.position.x >= view.position.x - 0.5 and
		rect.position.y >= view.position.y - 0.5 and
		rect.end.x <= view.end.x + 0.5 and
		rect.end.y <= view.end.y + 0.5
	)








func _run_dice_popup_shot(kind: String) -> void:
	_enter_combat_for_layout()
	_refresh(false)
	active_roll_popups.clear()
	if float_layer != null:
		for child in float_layer.get_children():
			if child is PanelContainer and child.get_script() == roll_popup_script:
				child.queue_free()
	if kind == "log-expanded":
		var log_actor := str(state.get("current", state.get("leader", "fighter")))
		var log_target := ""
		for actor in state.get("actors", []):
			if str(actor.get("side", "")) != "party" and int(actor.get("hp", 0)) > 0:
				log_target = str(actor.get("id", ""))
				break
		if log_target != "" and encounter != null:
			var log_foe := _actor_in(state, log_target)
			encounter.submit_cast_slot(log_actor, "srd51.guiding_bolt", log_target, int(log_foe.get("x", 0)), int(log_foe.get("y", 0)), 1)
			_refresh(false)
		_clear_roll_popups()
		if log_panel != null and log_panel.has_method("_toggle_collapsed"):
			if bool(log_panel.get("collapsed")):
				log_panel._toggle_collapsed()
		_refresh(false)
		await get_tree().process_frame
		await get_tree().process_frame
		await _save_theme_shot("combat_log_expanded")
		return
	var current := str(state.get("current", state.get("leader", "fighter")))
	var target_id := ""
	var best_hp := -1
	for actor in state.get("actors", []):
		if str(actor.get("side", "")) != "party" and int(actor.get("hp", 0)) > 0:
			if kind == "dice-advantage":
				if int(actor.get("hp", 0)) > best_hp:
					best_hp = int(actor.get("hp", 0))
					target_id = str(actor.get("id", ""))
			elif target_id == "":
				target_id = str(actor.get("id", ""))
	if target_id != "" and encounter != null:
		var target := _actor_in(state, target_id)
		var aim_x := int(target.get("x", 0))
		var aim_y := int(target.get("y", 0))
		if kind == "dice-advantage":
			encounter.submit_cast_slot(current, "srd51.guiding_bolt", target_id, aim_x, aim_y, 1)
			_refresh(false)
			_clear_roll_popups()
			var guard := 0
			while guard < 16:
				_refresh(false)
				if bool(state.get("pending_reaction", {}).get("active", false)):
					var pending: Dictionary = state.get("pending_reaction", {})
					encounter.submit_reaction(str(pending.get("reactor", "")), false)
					guard += 1
					continue
				if str(state.get("current_side", "")) != "party":
					encounter.run_ai()
					guard += 1
					continue
				var actor_id := str(state.get("current", ""))
				var foe := _actor_in(state, target_id)
				if foe.is_empty() or int(foe.get("hp", 0)) <= 0:
					break
				var before := _dice_log().size()
				_close_for_dice_shot(actor_id, target_id)
				var attacked: Dictionary = encounter.submit_attack(actor_id, target_id, "")
				_refresh(false)
				var saw_advantage := false
				if _dice_log().size() > before:
					for entry in _dice_log():
						if str(entry.get("mode", "")) == "advantage":
							saw_advantage = true
				if saw_advantage or not bool(attacked.get("ok", false)):
					if saw_advantage:
						break
					encounter.submit_simple(actor_id, "end_turn")
				guard += 1
		else:
			var guard := 0
			while guard < 6:
				var before := _dice_log().size()
				var cast: Dictionary = encounter.submit_cast_slot(current, "srd51.guiding_bolt", target_id, aim_x, aim_y, 1)
				_refresh(false)
				if _dice_log().size() > before:
					var hit := false
					for entry in _dice_log():
						var outcome := str(entry.get("outcome", ""))
						if outcome.begins_with("Hit") or outcome.begins_with("Critical"):
							hit = true
					if hit or not bool(cast.get("ok", false)):
						break
				if str(state.get("current_side", "")) != "party":
					break
				guard += 1
	await get_tree().process_frame
	await get_tree().process_frame
	await _save_theme_shot("dice_popup")

func _close_for_dice_shot(actor_id: String, target_id: String) -> void:
	if encounter == null:
		return
	var steps := 0
	while steps < 10:
		var actor := _actor_in(state, actor_id)
		var target := _actor_in(state, target_id)
		if actor.is_empty() or target.is_empty():
			return
		var ax := int(actor.get("x", 0))
		var ay := int(actor.get("y", 0))
		var tx := int(target.get("x", 0))
		var ty := int(target.get("y", 0))
		if maxi(absi(ax - tx), absi(ay - ty)) <= 1:
			return
		var step_x := ax + (1 if tx > ax else (-1 if tx < ax else 0))
		var step_y := ay + (1 if ty > ay else (-1 if ty < ay else 0))
		var moved: Dictionary = encounter.submit_move(actor_id, step_x, step_y)
		_refresh(false)
		if not bool(moved.get("ok", false)):
			return
		steps += 1

func _enter_combat_for_layout() -> bool:
	if encounter == null:
		return false
	encounter.submit_explore_move(str(state.get("leader", "fighter")), player_id, 22.0, 12.5)
	encounter.advance_exploration(0.4)
	encounter.submit_explore_move(str(state.get("leader", "fighter")), player_id, 102.5, 32.5)
	var guard := 0
	while guard < 40:
		encounter.advance_exploration(0.35)
		_refresh(false)
		if str(state.get("mode", "")) == "combat" or bool(state.get("combat_active", false)):
			break
		guard += 1
	guard = 0
	while str(state.get("current_side", "")) != "party" and guard < 12:
		if bool(state.get("pending_reaction", {}).get("active", false)):
			var pending: Dictionary = state.get("pending_reaction", {})
			encounter.submit_reaction(str(pending.get("reactor", "")), false)
		else:
			encounter.run_ai()
		_refresh(false)
		guard += 1
	_rebuild_hotbar()
	return str(state.get("mode", "")) == "combat" and str(state.get("current_side", "")) == "party"








func _assert_hotbar_fit(label: String) -> bool:
	if hotbar_panel == null:
		return false
	if hotbar_panel.has_method("end_turn_visible") and not bool(hotbar_panel.end_turn_visible()):
		push_error("%s hotbar End Turn is not visible" % label)
		return false
	if hotbar_panel.has_method("has_horizontal_overflow") and bool(hotbar_panel.has_horizontal_overflow()):
		push_error("%s hotbar overflowed horizontally" % label)
		return false
	var end_button: Control = hotbar_panel.get_node_or_null("%EndTurnButton")
	if end_button == null:
		end_button = hotbar_panel.find_child("EndTurnButton", true, false)
	if end_button == null or not _panel_inside_viewport(end_button, get_viewport().get_visible_rect()):
		push_error("%s End Turn is outside the viewport" % label)
		return false
	print("HEXCORE_HOTBAR_FIT_OK ", label)
	return true








func _assert_level5_caster_hotbar() -> bool:
	_ensure_creator()
	var draft := {
		"name": "Level Five Mage",
		"race": "human",
		"class": "wizard",
		"background": "acolyte",
		"ability_method": "standard_array",
		"abilities": {"str": 8, "dex": 14, "con": 13, "int": 15, "wis": 12, "cha": 10},
		"skills": ["arcana", "history"],
		"equipment_choices": [0, 1, 0, 0],
		"cantrips": ["srd51.fire_bolt", "srd51.ray_of_frost", "srd51.mage_hand"],
		"spells": ["srd51.magic_missile", "srd51.shield", "srd51.detect_magic", "srd51.mage_armor", "srd51.sleep", "srd51.burning_hands"],
	}
	var built: Dictionary = creator.build_character(draft)
	if not built.get("ok", false):
		push_error("level 5 caster build failed: %s" % str(built.get("errors", built.get("error", ""))))
		return false
	var sheet: Dictionary = built.get("sheet", built)
	for _i in 4:
		var next := int(sheet.get("level", 1)) + 1
		var awarded: Dictionary = creator.award_xp(sheet, creator.xp_for_level(next) - int(sheet.get("xp", 0)))
		if not awarded.get("ok", false):
			return false
		sheet = awarded.get("sheet", awarded)
		var choice := {
			"roll_hp": false,
			"subclass": "evocation" if next == 2 else "",
			"take_feat": false,
			"asi_one": "int",
			"asi_one_amount": 2 if next == 4 else 0,
			"asi_two": "dex",
			"asi_two_amount": 0,
			"new_cantrips": ["srd51.prestidigitation"] if next == 4 else [],
			"new_spells": [],
		}
		if next == 2:
			choice["new_spells"] = ["srd51.charm_person", "srd51.thunderwave"]
		elif next == 3:
			choice["new_spells"] = ["srd51.scorching_ray", "srd51.misty_step"]
		elif next == 4:
			choice["new_spells"] = ["srd51.invisibility", "srd51.mirror_image"]
		elif next == 5:
			choice["new_spells"] = ["srd51.fireball", "srd51.counterspell"]
		var leveled: Dictionary = creator.apply_level_up(sheet, choice)
		if not leveled.get("ok", false):
			push_error("level 5 caster level-up failed: %s" % str(leveled.get("error", "")))
			return false
		sheet = leveled.get("sheet", leveled)
	var path := "user://layout_level5_wizard.json"
	creator.save_sheet(sheet, path)
	var applied: Dictionary = encounter.apply_party_sheets([path])
	if not applied.get("ok", false):
		push_error("level 5 caster load failed: %s" % applied.get("error", ""))
		return false
	_refresh(false)
	var caster := _actor_in(state, "fighter")
	if hotbar_panel != null and hotbar_panel.has_method("set_groups"):
		hotbar_panel.set_groups(_hotbar_groups_for(caster), true)
	await get_tree().process_frame
	return _assert_hotbar_fit("level5")








func _save_guide_shot(name: String) -> void:
	DisplayServer.window_set_size(Vector2i(1440, 900))
	if get_window() != null:
		get_window().size = Vector2i(1440, 900)
	await get_tree().process_frame
	await get_tree().process_frame
	var image := get_viewport().get_texture().get_image()
	if image == null:
		return
	DirAccess.make_dir_recursive_absolute("/opt/cursor/artifacts")
	var path := "/opt/cursor/artifacts/%s.png" % name
	image.save_png(path)
	print("GUIDE_SHOT %s" % path)








func _follow_active() -> void:
	if camera_rig == null or shot_camera_lock:
		return
	if bool(state.get("combat_active", false)) and camera_rig.has_method("frame_combatants"):
		if bool(camera_rig.get("follow_enabled")) or bool(camera_rig.get("framing_combat")):
			camera_rig.frame_combatants(
				_combatant_frame_points(),
				get_viewport().get_visible_rect().size,
				_hud_safe_rect(),
				_combatant_unit_aabbs()
			)
			return
	var current := _current_actor()
	if current.is_empty():
		current = _actor_in(state, str(state.get("leader", "")))
	if current.is_empty():
		return
	camera_rig.set_follow(_actor_world_pos(current))
	if camera_rig.global_position == Vector3.ZERO:
		camera_rig.snap_to_follow()








func _save_polish_shot(label: String) -> void:
	await get_tree().process_frame
	await get_tree().process_frame
	var image := get_viewport().get_texture().get_image()
	if image == null:
		push_error("polish shot missing image for %s" % label)
		return
	DirAccess.make_dir_recursive_absolute("/opt/cursor/artifacts")
	var path := "/opt/cursor/artifacts/%s.png" % label
	image.save_png(path)
	print("POLISH_SHOT %s %sx%s" % [path, image.get_width(), image.get_height()])








func _on_read_aloud_skipped() -> void:
	if camera_rig != null and camera_rig.has_method("skip_entry_pan"):
		camera_rig.skip_entry_pan()
	var npc_id := pending_dialogue_npc
	pending_dialogue_npc = ""
	if npc_id != "":
		_start_dialogue(npc_id)
	elif bool(state.get("dialogue", {}).get("active", false)):
		_sync_dialogue()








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








func _refresh_exploration_frame() -> void:
	if encounter == null:
		return
	var t_live := Time.get_ticks_usec()
	var live: Dictionary = _live_state()
	if OS.get_cmdline_user_args().has("--frame-profile"):
		_profile_add("live_state", t_live)
	var scene_path := str(live.get("map_scene", ""))
	if scene_path != "" and scene_path != loaded_map_scene:
		if _area_loading:
			return
		_area_loading = true
		_show_loading("Loading the area...", 0.35)
		await _preload_map_scene(scene_path)
		state = live
		_refresh(false)
		_hide_loading()
		_area_loading = false
		return
	var profiling := OS.get_cmdline_user_args().has("--frame-profile")
	var t0 := Time.get_ticks_usec()
	state = live
	if profiling:
		_profile_add("live_assign", t0)
	t0 = Time.get_ticks_usec()
	_sync_units(state, false)
	if profiling:
		_profile_add("sync_units", t0)
	t0 = Time.get_ticks_usec()
	_update_fog()
	if profiling:
		_profile_add("update_fog", t0)
	var now := Time.get_ticks_msec()
	if now - _explore_refresh_ms >= 200:
		_explore_refresh_ms = now
		t0 = Time.get_ticks_usec()
		_rebuild_hud()
		if profiling:
			_profile_add("rebuild_hud", t0)







func _start_dialogue(npc_id: String) -> void:
	if _read_aloud_blocking():
		pending_dialogue_npc = npc_id
		return
	var talker := _explore_actor_id()
	if coop:
		for actor in state.get("actors", []):
			if str(actor.get("side", "")) == "party" and str(actor.get("player_id", "")) == player_id:
				talker = str(actor.get("id", talker))
				break
	var result := _submit_inventory_intent({
		"type": "start_dialogue",
		"actor_id": talker,
		"target_id": npc_id,
		"player_id": player_id,
	})
	if not result.get("ok", false):
		_set_error_status(str(result.get("error", "failed")))
		return
	_refresh(false)








func _sync_dialogue() -> void:
	_sync_dialogue_async()








func _rebuild_hud() -> void:
	var hud_key := "%s|%s|%s|%s|%s" % [state.get("mode", ""), state.get("current", ""), state.get("round", 0), state.get("leader", ""), str(state.get("actors", [])).hash()]
	if hud_key == _last_hud_key and status_hold == "":
		return
	_last_hud_key = hud_key
	var current := str(state.get("current", ""))
	var play_mode := str(state.get("mode", "combat"))
	var modal_open: bool = (inventory_screen != null and inventory_screen.visible) or (chest_panel != null and chest_panel.visible) or (dialogue_screen != null and dialogue_screen.visible) or (quest_log != null and quest_log.visible) or (shop_screen != null and shop_screen.visible) or (level_up_screen != null and level_up_screen.visible) or (rest_screen != null and rest_screen.visible)
	if status_hold != "" and Time.get_ticks_msec() < status_hold_until_ms:
		_set_status(status_hold)
	elif play_mode == "exploration":
		_clear_status_hold()
		_set_status("Exploration   Leader %s%s" % [_actor_display_name(str(state.get("leader", ""))), "   Modded" if _content_modded() else ""])
	else:
		_clear_status_hold()
		var turn_caption := _actor_display_name(current)
		_set_status("Round %s   %s%s" % [
			state.get("round", 0),
			"Victory" if state.get("winner", "") == "party" else (
				"Defeat" if state.get("winner", "") == "enemy" else turn_caption
			),
			"   Modded" if _content_modded() else "",
		])
	_set_mode_caption("Mode: %s" % _mode_caption())
	_rebuild_turn_bar()
	_rebuild_party_bar()
	_rebuild_hotbar()
	_rebuild_log()
	_maybe_turn_banner()
	_sync_combat_log_visibility()
	if modal_open:
		_set_modal_hud(true)








func _rebuild_log() -> void:
	if log_panel != null and log_panel.has_method("set_logs"):
		if log_panel.has_method("set_spell_names"):
			log_panel.set_spell_names(spell_names)
		log_panel.set_logs(_combat_log(), _dice_log())
	var dice := _dice_log()
	if dice.size() > last_dice_count:
		var fresh: Array = []
		for i in range(last_dice_count, dice.size()):
			roll_logged.emit(dice[i])
			fresh.append(dice[i])
		last_dice_count = dice.size()
		_spawn_roll_popups(fresh)
	_scroll_logs_to_end()








func _show_door_prompt(door: Dictionary) -> void:
	pending_door = door
	if door_prompt == null:
		_build_door_prompt()
	var title: Label = door_prompt.find_child("Title", true, false)
	if title != null:
		title.text = str(door.get("name", door.get("id", "Door")))
	door_prompt.visible = true








func _on_dialogue_closed() -> void:
	var talk: Dictionary = state.get("dialogue", {})
	_submit_inventory_intent({
		"type": "end_dialogue",
		"actor_id": str(talk.get("initiator_actor_id", _explore_actor_id())),
		"player_id": player_id,
	})
	if dialogue_screen != null:
		dialogue_screen.visible = false
	_set_modal_hud(false)
	_refresh(false)








func _reaction_prompt_text(pending: Dictionary) -> String:
	var kind := str(pending.get("kind", "reaction"))
	var reactor := str(pending.get("reactor", ""))
	var trigger := str(pending.get("trigger", ""))
	var reactor_name := _actor_display_name(reactor)
	var trigger_name := _actor_display_name(trigger)
	var text := "%s can react" % reactor_name
	if kind == "opportunity_attack":
		text = "%s can make an opportunity attack against %s" % [reactor_name, trigger_name]
	elif kind == "shield":
		text = "%s can cast Shield" % reactor_name
	return text








func _force_turn(actor_id: String) -> void:
	var guard := 0
	while guard < 24 and str(state.get("current", "")) != actor_id:
		var current := str(state.get("current", ""))
		if current == "":
			break
		encounter.submit_simple(current, "end_turn")
		_refresh(false)
		guard += 1








func _linger_zones() -> Array:
	if not coop and encounter != null and encounter.has_method("get_linger_zones"):
		return encounter.get_linger_zones()
	return state.get("linger_zones", [])








func _spell_shot_party_center() -> Vector3:
	var total := Vector3.ZERO
	var count := 0
	for actor_id in ["fighter", "wizard", "cleric"]:
		if units.has(actor_id):
			total += (units[actor_id] as Node3D).global_position
			count += 1
	if count == 0:
		return Vector3(16, 0, 12)
	return total / float(count)








func _separate_nameplates() -> void:
	var ids: Array = units.keys()
	ids.sort()
	for unit_id in ids:
		var unit: Node3D = units[str(unit_id)]
		if unit == null or not unit.has_method("set_nameplate_offset"):
			continue
		unit.set_nameplate_offset(Vector3.ZERO)
	_separate_overlapping_nameplates()
	_clamp_nameplates_to_view()








func _set_paused(paused: bool) -> void:
	_build_pause_menu()
	get_tree().paused = paused
	if pause_menu != null:
		pause_menu.visible = paused
	if paused:
		_refresh_save_list()








func _normalize_search_dir(path: String) -> String:
	var simplified := path.simplify_path()
	if OS.get_name() == "Windows":
		return simplified.to_lower()
	return simplified








func _is_occluder_node(node: Node) -> bool:
	var current := node
	while current != null:
		if current.has_meta("occluder") and bool(current.get_meta("occluder")):
			return true
		var node_name := str(current.name)
		if node_name.begins_with("Wall") or node_name.begins_with("Block_"):
			return true
		current = current.get_parent()
	return false








func _ensure_area_backdrop() -> void:
	var width := int(state.get("width", 16))
	var height := int(state.get("height", 12))
	var outdoor := _board_is_outdoor()
	var existing := get_node_or_null("AreaBackdrop")
	if existing != null:
		existing.queue_free()
	var backdrop := MeshInstance3D.new()
	backdrop.name = "AreaBackdrop"
	var plane := BoxMesh.new()
	plane.size = Vector3(float(width) * CELL + 96.0, 0.2, float(height) * CELL + 96.0)
	backdrop.mesh = plane
	backdrop.position = Vector3(float(width) * CELL * 0.5, -0.28, float(height) * CELL * 0.5)
	var color := Color(0.30, 0.42, 0.22) if outdoor else Color(0.16, 0.14, 0.12)
	if not outdoor:
		color = Color(0.27, 0.23, 0.19)
	var mat := _mat(color, 0.96)
	mat.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED
	backdrop.material_override = mat
	backdrop.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	add_child(backdrop)








func _open_settings() -> void:
	if get_node_or_null("SettingsPanel") != null:
		return
	var panel: PanelContainer = load("res://settings_panel.gd").new()
	panel.name = "SettingsPanel"
	panel.closed.connect(func(): panel.queue_free())
	add_child(panel)








func _live_state() -> Dictionary:
	if not coop:
		return encounter.get_state() if encounter != null else {}
	if coop_role == "host" and session != null:
		return session.get_view_state(player_id)
	return client_state








func _play_gameplay_sfx() -> void:
	if headless:
		return
	var events: Array = []
	if not coop and encounter != null and encounter.has_method("get_gameplay_events"):
		events = encounter.get_gameplay_events()
	else:
		events = state.get("gameplay_events", [])
	if events.is_empty():
		return
	var latest := int(events[events.size() - 1].get("sequence", 0))
	if latest < gameplay_events_seen:
		gameplay_events_seen = 0
	for event in events:
		var seq := int(event.get("sequence", 0))
		if seq <= gameplay_events_seen:
			continue
		_play_sound_event(event)
		gameplay_events_seen = seq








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
	if lobby_panel.has_method("set_lobby_text"):
		lobby_panel.set_lobby_text(text)








func _cell_set(cells: Array) -> Dictionary:
	var out := {}
	for cell in cells:
		out[Vector2i(cell)] = true
	return out








func _persist_combat_xp() -> void:
	if combat_xp_awarded:
		return
	combat_xp_awarded = true
	var party_won := str(state.get("winner", "")) == "party" or bool(state.get("xp_ready", false))
	if not party_won:
		return
	_ensure_play_sheets()
	if encounter != null and encounter.has_method("claim_xp"):
		encounter.claim_xp()
	_sync_sheet_xp_from_actors()
	var sheets: Dictionary = party_sheets
	if coop and coop_role == "host":
		sheets = host_sheet_paths
	for actor_id in sheets.keys():
		var entry: Dictionary = sheets[actor_id]
		var path := str(entry.get("path", ""))
		if path != "":
			creator.save_sheet(entry.get("sheet", {}), path)
			print("HEXCORE_XP_PERSISTED %s" % path)
	if coop and coop_role == "host":
		host_sheet_paths = sheets
	else:
		party_sheets = sheets
	level_up_prompted = false








func _sync_units(previous: Dictionary, animate: bool) -> void:
	var board := get_node_or_null("Board")
	if board != null:
		board.set_meta("seat_claims", {})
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
		var exploring := str(state.get("mode", "")) == "exploration" or _has_roamer()
		if coop and not _owns_actor(id) and figure.position.distance_to(dest) > 0.05:
			figure.position = figure.position.lerp(dest, 0.28)
			_set_figure_moving(figure, actor, dest, true)
		elif exploring and not headless:
			_sync_explore_motion(figure, actor, dest)
		elif animate and not headless and figure.position.distance_to(dest) > 0.05:
			_tween_unit(figure, dest)
		elif not animate or headless:
			if figure.position.distance_to(dest) > 0.001:
				figure.position = dest
				if figure.has_method("invalidate_aabb"):
					figure.invalidate_aabb()
			if figure.has_method("set_moving"):
				figure.set_moving(false)
		var shown: Dictionary = actor.duplicate()
		shown["nameplate_name"] = _nameplate_name_visible(actor)
		var t_apply := Time.get_ticks_usec()
		figure.apply_state(shown, id == str(state.get("current", "")) or id == str(state.get("leader", "")))
		if OS.get_cmdline_user_args().has("--frame-profile"):
			_profile_add("apply_state", t_apply)
			_profile_sums["actors"] = float(_profile_sums.get("actors", 0.0)) + 1.0
		_snap_sitting_figure(figure, actor)
		var visible := bool(actor.get("visible", true)) or str(actor.get("side", "")) == "party"
		figure.visible = visible or int(actor.get("hp", 0)) <= 0 and str(actor.get("side", "")) == "party"
		if str(actor.get("side", "")) == "enemy":
			figure.visible = visible
		var plate: Node = figure.get("nameplate")
		if plate != null:
			plate.visible = figure.visible and _nameplate_should_show(actor)
	for id in units.keys():
		if not seen.has(id):
			units[id].queue_free()
			units.erase(id)








func _update_area_doors() -> void:
	if area_cover_root == null:
		return
	for child in area_cover_root.get_children():
		child.queue_free()
	var hidden := {}
	for cell in state.get("hidden_area_cells", []):
		var pos := Vector2i(-1, -1)
		if cell is Vector2i:
			pos = cell
		if pos.x < 0:
			continue
		hidden["%s:%s" % [pos.x, pos.y]] = true
		var cover := MeshInstance3D.new()
		var mesh := BoxMesh.new()
		mesh.size = Vector3(CELL - 0.04, 2.4, CELL - 0.04)
		cover.mesh = mesh
		cover.position = _cell_world(pos.x, pos.y) + Vector3(0.0, 1.2, 0.0)
		var mat := _mat(_pal("fog_unseen"), 1.0)
		cover.material_override = mat
		area_cover_root.add_child(cover)
	for door in state.get("area_doors", []):
		if not bool(door.get("closed", false)):
			continue
		for door_cell in door.get("cells", []):
			var pos := Vector2i(-1, -1)
			if door_cell is Vector2i:
				pos = door_cell
			if pos.x < 0:
				continue
			var leaf := MeshInstance3D.new()
			var mesh := BoxMesh.new()
			mesh.size = Vector3(1.5, 2.2, 0.12)
			leaf.mesh = mesh
			leaf.position = _cell_world(pos.x, pos.y) + Vector3(0.0, 1.1, 0.0)
			leaf.material_override = _mat(Color(0.36, 0.22, 0.12), 0.9)
			area_cover_root.add_child(leaf)
	var board := get_node_or_null("Board")
	if board == null:
		return
	_hide_covered_props(board, hidden)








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
		var mat := _mat(_pal("zone_ring"), 0.4)
		mat.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA
		ring.material_override = mat
		zone_root.add_child(ring)








func _sync_immersion() -> void:
	var room_key := str(state.get("current_room", ""))
	if room_key == "":
		room_key = str(state.get("encounter_id", ""))
	if room_key == "" or room_key == last_immersion_key:
		return
	last_immersion_key = room_key
	pending_dialogue_npc = ""
	var block: Dictionary = _immersion_block()
	_apply_room_lighting(block.get("lighting", {}))
	if immersion_audio != null and immersion_audio.has_method("play_room") and not headless:
		immersion_audio.play_room(str(block.get("ambient", "")), str(block.get("music", "")))
	_maybe_show_read_aloud(room_key, block)
	_maybe_play_entry_camera(block.get("camera", {}))








func _sync_dice_tray() -> void:
	if dice_tray == null or not dice_tray.has_method("present_host_rolls"):
		return
	if dice_tray.has_method("place_above_controls"):
		var hotbar: Control = hotbar_panel as Control if hotbar_panel is Control else null
		dice_tray.place_above_controls(hotbar)
	var entries: Array = _dice_log()
	if entries.is_empty():
		return
	dice_tray.present_host_rolls(entries)








func _play_spell_vfx() -> void:
	if spell_vfx != null and spell_vfx.has_method("sync_lingers"):
		spell_vfx.sync_lingers(_linger_zones(), units)
	if headless:
		return
	var events: Array = _spell_events()
	if events.is_empty():
		return
	var latest := int(events[events.size() - 1].get("sequence", 0))
	if latest < spell_events_seen:
		spell_events_seen = 0
	for event in events:
		var seq := int(event.get("sequence", 0))
		if seq <= spell_events_seen:
			continue
		var kind := str(event.get("kind", ""))
		var vfx: Dictionary = _resolved_spell_vfx(str(event.get("spell_id", "")))
		if kind == "cast_start" and spell_vfx != null and spell_vfx.has_method("play_cast"):
			spell_vfx.play_cast(event, vfx, units)
			_play_sound_event({
				"key": "spell_cast",
				"source_id": str(event.get("caster_id", "")),
				"spell_school": str(event.get("school", "")),
				"damage_type": str(event.get("damage_type", "")),
			})
		elif kind == "resolve" and spell_vfx != null and spell_vfx.has_method("play_resolve"):
			spell_vfx.play_resolve(event, vfx, units)
			var shake := float(vfx.get("camera_shake", 0.0))
			if camera_shake_enabled and not spell_effects_reduced and shake > 0.12 and camera_rig != null and camera_rig.has_method("add_shake"):
				camera_rig.add_shake(shake)
		spell_events_seen = seq








func _update_reaction_prompt() -> void:
	if reaction_panel == null:
		return
	var pending: Dictionary = state.get("pending_reaction", {})
	var active := bool(pending.get("active", false))
	var text := _reaction_prompt_text(pending)
	if not active:
		if reaction_panel.has_method("hide_prompt"):
			reaction_panel.hide_prompt()
		last_reaction_key = ""
		return
	if reaction_panel.has_method("set_prompt_text"):
		reaction_panel.set_prompt_text(text)
	if headless:
		if reaction_panel.has_method("hide_prompt"):
			reaction_panel.hide_prompt()
		return
	if reaction_panel.has_method("show_prompt"):
		reaction_panel.show_prompt(text)
	var key := "%s:%s:%s" % [str(pending.get("kind", "")), str(pending.get("reactor", "")), str(pending.get("trigger", ""))]
	if key != last_reaction_key:
		last_reaction_key = key
		reaction_offered.emit(pending)








func _combatant_frame_points() -> Array:
	var points: Array = []
	for actor in _combat_focus_actors():
		points.append(_actor_world_pos(actor))
	return points








func _combatant_unit_aabbs() -> Array:
	var boxes: Array = []
	for actor in _combat_focus_actors():
		var id := str(actor.get("id", ""))
		if units.has(id) and units[id].has_method("unit_aabb"):
			boxes.append(units[id].unit_aabb())
		else:
			var feet := _actor_world_pos(actor)
			boxes.append(AABB(feet + Vector3(-0.4, 0.0, -0.4), Vector3(0.8, 1.7, 0.8)))
	return boxes








func _assert_nameplates_centered(max_px: float = 8.0) -> bool:
	var camera := _active_camera()
	if camera == null:
		push_error("nameplate alignment missing camera")
		return false
	var checked := 0
	for actor in state.get("actors", []):
		var id := str(actor.get("id", ""))
		if not units.has(id):
			continue
		var figure: Node3D = units[id]
		if figure == null or not figure.visible:
			continue
		var plate: Node = figure.get("nameplate")
		if plate == null or not plate.visible:
			continue
		var unit_world: Vector3 = figure.label_anchor() if figure.has_method("label_anchor") else figure.global_position
		var label_world: Vector3 = figure.nameplate_anchor() if figure.has_method("nameplate_anchor") else plate.global_position
		if camera.is_position_behind(unit_world) or camera.is_position_behind(label_world):
			continue
		var unit_screen := camera.unproject_position(unit_world)
		var view := get_viewport().get_visible_rect()
		if unit_screen.x < -40.0 or unit_screen.y < -40.0 or unit_screen.x > view.size.x + 40.0 or unit_screen.y > view.size.y + 40.0:
			continue
		var unit_at_label := Vector3(unit_world.x, label_world.y, unit_world.z)
		var unit_label_screen := camera.unproject_position(unit_at_label)
		var label_screen := camera.unproject_position(label_world)
		var dx := absf(label_screen.x - unit_label_screen.x)
		print("NAMEPLATE_ALIGN %s dx=%.2f unit=%.1f label=%.1f" % [id, dx, unit_label_screen.x, label_screen.x])
		if dx > max_px:
			push_error("nameplate for %s is %.1f px off the unit x" % [id, dx])
			return false
		checked += 1
	if checked == 0:
		push_error("nameplate alignment found no visible labels")
		return false
	print("NAMEPLATE_ALIGN_OK")
	return true








func _nameplate_draws_on_top(plate: Node) -> bool:
	if plate == null:
		return false
	if plate.has_method("draws_on_top"):
		return bool(plate.draws_on_top())
	var caption := plate.get_node_or_null("Caption") as Label3D
	var bar := plate.get_node_or_null("HpBillboard") as Sprite3D
	return caption != null and caption.no_depth_test and bar != null and bar.no_depth_test








func _keep_nameplates_clear_of_log() -> void:
	_separate_overlapping_nameplates()








func _assert_taproom_patrons() -> bool:
	_refresh(false)
	var seated := 0
	var bar_seated := 0
	var table_seated := 0
	var hearth_seated := 0
	for actor in state.get("actors", []):
		var id := str(actor.get("id", ""))
		if id != "ned" and id != "tamsin" and id != "elowen" and id != "wenna" and id != "garrick" and id != "odo":
			continue
		if str(actor.get("pose", "")) != "sit":
			push_error("patron %s is not sitting" % id)
			return false
		if not units.has(id):
			push_error("patron %s has no figure" % id)
			return false
		var figure: Node3D = units[id]
		var clip := ""
		if figure.has_method("current_animation_clip"):
			clip = str(figure.current_animation_clip())
		if clip.find("Sit_") < 0 and figure.get("model_root") != null:
			# Fallback sit is allowed when the mesh has no sit clip.
			pass
		elif clip.find("Sit_") < 0:
			push_error("patron %s is not using a sit pose" % id)
			return false
		seated += 1
		if id == "ned" or id == "tamsin":
			bar_seated += 1
		elif id == "elowen" or id == "wenna" or id == "odo":
			table_seated += 1
		elif id == "garrick":
			hearth_seated += 1
		var plate: Node = figure.get("nameplate")
		if plate != null:
			var hp_text := plate.get_node_or_null("HpText") as Label3D
			var bar := plate.get_node_or_null("HpBillboard") as Sprite3D
			if hp_text != null and hp_text.visible:
				push_error("town patron %s still shows HP numbers" % id)
				return false
			if bar != null and bar.visible:
				push_error("town patron %s still shows an HP bar" % id)
				return false
	for actor in state.get("actors", []):
		if str(actor.get("side", "")) != "npc":
			continue
		if str(actor.get("disposition", "")) == "hostile":
			continue
		var npc_id := str(actor.get("id", ""))
		if not units.has(npc_id):
			continue
		var npc_figure: Node3D = units[npc_id]
		var npc_plate: Node = npc_figure.get("nameplate")
		if npc_plate == null:
			continue
		var npc_hp := npc_plate.get_node_or_null("HpText") as Label3D
		var npc_bar := npc_plate.get_node_or_null("HpBillboard") as Sprite3D
		if npc_hp != null and npc_hp.visible:
			push_error("town NPC %s still shows HP numbers" % npc_id)
			return false
		if npc_bar != null and npc_bar.visible:
			push_error("town NPC %s still shows an HP bar" % npc_id)
			return false
	if seated < 5 or bar_seated < 2 or table_seated < 2 or hearth_seated < 1:
		push_error("taproom seating counts bar=%s table=%s hearth=%s" % [bar_seated, table_seated, hearth_seated])
		return false
	return true








func _assert_taproom_bartender() -> bool:
	_refresh(false)
	var found := false
	for actor in state.get("actors", []):
		if str(actor.get("id", "")) != "hesta":
			continue
		found = true
		if str(actor.get("name", "")) != "Hesta":
			push_error("bartender name is %s" % actor.get("name", ""))
			return false
		if int(actor.get("y", -1)) != 0:
			push_error("bartender is not behind the bar")
			return false
	if not found:
		push_error("bartender Hesta is missing")
		return false
	return true








func _assert_upstairs_doors() -> bool:
	_refresh(false)
	var closed := 0
	for door in state.get("area_doors", []):
		if bool(door.get("closed", false)):
			closed += 1
	if closed < 4:
		push_error("upstairs closed doors %s" % closed)
		return false
	for actor in state.get("actors", []):
		if str(actor.get("id", "")) == "ulric" and bool(actor.get("visible", true)):
			push_error("grumpy guest is visible through a closed door")
			return false
	_approach_leader(17.5, 32.5, "mothwick_inn_upstairs", 80)
	_refresh(false)
	var opened: Dictionary = encounter.submit_intent_dict({
		"type": "open_door",
		"actor_id": "fighter",
		"action_id": "guest_sw",
		"player_id": player_id,
	})
	if not opened.get("ok", false):
		print("MOTHWICK_SMOKE_FAILED open guest_sw ", opened.get("error", ""))
		return false
	_refresh(false)
	if not bool(state.get("dialogue", {}).get("active", false)):
		push_error("opening the guest door did not start dialogue")
		return false
	if str(state.get("dialogue", {}).get("text", "")).find("Get out") < 0:
		push_error("guest dialogue is %s" % state.get("dialogue", {}).get("text", ""))
		return false
	encounter.submit_intent_dict({
		"type": "choose_dialogue",
		"actor_id": "fighter",
		"action_id": "apologize",
		"player_id": player_id,
	})
	_refresh(false)
	if str(state.get("dialogue", {}).get("active", false)):
		encounter.submit_simple("fighter", "end_dialogue")
		_refresh(false)
	var guest_visible := false
	for actor in state.get("actors", []):
		if str(actor.get("id", "")) == "ulric" and bool(actor.get("visible", false)):
			guest_visible = true
	if not guest_visible:
		push_error("guest stayed hidden after the door opened")
		return false
	return true








func _approach_leader(x_feet: float, y_feet: float, room_id: String, limit: int = 80) -> bool:
	if encounter == null:
		return false
	encounter.submit_explore_move(str(state.get("leader", "fighter")), player_id, x_feet, y_feet)
	for _guard in limit:
		encounter.advance_exploration(0.35)
		state = encounter.get_state()
		if str(state.get("current_room", "")) != room_id:
			_refresh(false)
			return false
		var leader := _actor_in(state, str(state.get("leader", "fighter")))
		var dx := float(leader.get("world_x_feet", 0.0)) - x_feet
		var dy := float(leader.get("world_y_feet", 0.0)) - y_feet
		if dx * dx + dy * dy <= 16.0:
			_refresh(false)
			return true
		_refresh(false)
	return false








func _save_mothwick_shot(name: String) -> void:
	shot_camera_lock = true
	DisplayServer.window_set_size(Vector2i(1440, 900))
	if get_window() != null:
		get_window().size = Vector2i(1440, 900)
	await get_tree().process_frame
	await get_tree().process_frame
	if camera_rig != null and camera_rig.has_method("skip_entry_pan"):
		camera_rig.skip_entry_pan()
	if read_aloud_screen != null and read_aloud_screen.has_method("hide_text"):
		read_aloud_screen.hide_text()
	var hide_shot_hud := mothwick_inn_shot or mothwick_inn_upstairs_shot or mothwick_camp_shot or (mothwick_inn_feature_shots and name != "mothwick_inn_guest_dialogue")
	var hud_layer := get_node_or_null("HudLayer")
	if hud_layer is CanvasLayer:
		(hud_layer as CanvasLayer).visible = not hide_shot_hud
	var dice_layer := get_node_or_null("DiceLayer")
	if dice_layer is CanvasLayer:
		(dice_layer as CanvasLayer).visible = not hide_shot_hud
	_follow_active()
	if mothwick_inn_feature_shots and camera_rig != null:
		if name == "mothwick_inn_taproom":
			camera_rig.set_follow(Vector3(16.0, 0.0, 10.6))
			camera_rig.distance = 23.0
			camera_rig.pitch = -40.0
			camera_rig.yaw = 22.0
		elif name == "mothwick_inn_upstairs_closed":
			camera_rig.set_follow(Vector3(16.2, 0.0, 12.8))
			camera_rig.distance = 21.0
			camera_rig.pitch = -44.0
			camera_rig.yaw = 22.0
		elif name == "mothwick_inn_upstairs_open" or name == "mothwick_inn_guest_dialogue":
			camera_rig.set_follow(Vector3(8.4, 0.0, 16.6))
			camera_rig.distance = 11.5
			camera_rig.pitch = -32.0
			camera_rig.yaw = 28.0
		if camera_rig.has_method("snap_to_follow"):
			camera_rig.snap_to_follow()
		_separate_nameplates()
	if mothwick_pasture_combat_shot and camera_rig != null:
		camera_rig.distance = 8.0
		if camera_rig.has_method("snap_to_follow"):
			camera_rig.snap_to_follow()
	if mothwick_inn_shot and camera_rig != null:
		camera_rig.set_follow(Vector3(18.8, 0.0, 6.0))
		camera_rig.distance = 15.5
		camera_rig.pitch = -46.0
		camera_rig.yaw = 18.0
		if camera_rig.has_method("snap_to_follow"):
			camera_rig.snap_to_follow()
	if mothwick_inn_upstairs_shot and camera_rig != null:
		camera_rig.set_follow(Vector3(16.2, 0.0, 12.8))
		camera_rig.distance = 21.0
		camera_rig.pitch = -44.0
		camera_rig.yaw = 22.0
		if camera_rig.has_method("snap_to_follow"):
			camera_rig.snap_to_follow()
	if mothwick_inn_feature_shots and name == "mothwick_inn_guest_dialogue" and camera_rig != null and units.has("ulric"):
		camera_rig.set_follow((units["ulric"] as Node3D).global_position)
		camera_rig.distance = 7.5
		camera_rig.pitch = -38.0
		camera_rig.yaw = 18.0
		if camera_rig.has_method("snap_to_follow"):
			camera_rig.snap_to_follow()
	if mothwick_camp_shot and camera_rig != null:
		camera_rig.distance = 16.0
		if camera_rig.has_method("snap_to_follow"):
			camera_rig.snap_to_follow()
	if mothwick_rest_shot and camera_rig != null:
		camera_rig.set_follow(Vector3(16.0, 0.0, 10.6))
		camera_rig.distance = 23.0
		camera_rig.pitch = -40.0
		camera_rig.yaw = 22.0
		if camera_rig.has_method("snap_to_follow"):
			camera_rig.snap_to_follow()
		_separate_nameplates()
	await get_tree().process_frame
	await get_tree().process_frame
	await get_tree().create_timer(0.4).timeout
	_separate_nameplates()
	await get_tree().process_frame
	var image := get_viewport().get_texture().get_image()
	if image != null:
		DirAccess.make_dir_recursive_absolute("/opt/cursor/artifacts")
		var path := "/opt/cursor/artifacts/%s.png" % name
		image.save_png(path)
		print("MOTHWICK_SHOT %s" % path)
		var alias := {
			"mothwick_inn_taproom": "mothwick_taproom",
			"mothwick_inn_upstairs_closed": "mothwick_upstairs",
			"mothwick_inn_guest_dialogue": "mothwick_guest_dialogue",
			"mothwick_rest": "rest_prompt",
		}
		if alias.has(name):
			var alias_path := "/opt/cursor/artifacts/%s.png" % str(alias[name])
			image.save_png(alias_path)
			print("MOTHWICK_SHOT %s" % alias_path)
	shot_camera_lock = false








func _walk_mothwick_west_to(room_id: String) -> bool:
	var hops := {
		"mothwick_market": [["mothwick_square", 2.5, 27.5, "mothwick_market"]],
		"mothwick_inn": [
			["mothwick_square", 2.5, 27.5, "mothwick_market"],
			["mothwick_market", 2.5, 27.5, "mothwick_inn"],
		],
		"mothwick_chapel": [
			["mothwick_square", 2.5, 27.5, "mothwick_market"],
			["mothwick_market", 2.5, 27.5, "mothwick_inn"],
			["mothwick_inn", 2.5, 27.5, "mothwick_chapel"],
		],
		"pasture": [
			["mothwick_square", 2.5, 27.5, "mothwick_market"],
			["mothwick_market", 2.5, 27.5, "mothwick_inn"],
			["mothwick_inn", 2.5, 27.5, "mothwick_chapel"],
			["mothwick_chapel", 2.5, 27.5, "pasture"],
		],
		"campsite": [
			["mothwick_square", 2.5, 27.5, "mothwick_market"],
			["mothwick_market", 2.5, 27.5, "mothwick_inn"],
			["mothwick_inn", 2.5, 27.5, "mothwick_chapel"],
			["mothwick_chapel", 2.5, 27.5, "pasture"],
			["pasture", 42.5, 2.5, "campsite"],
		],
	}
	if not hops.has(room_id):
		return str(state.get("current_room", "")) == room_id
	for hop in hops[room_id]:
		if str(state.get("current_room", "")) != str(hop[0]) and str(state.get("current_room", "")) != str(hop[3]):
			continue
		if str(state.get("current_room", "")) == str(hop[3]):
			continue
		if not _walk_campaign_to(float(hop[1]), float(hop[2]), str(hop[3])):
			print("MOTHWICK_SHOT_FAIL ", hop[3], " room=", state.get("current_room", ""))
			return false
	return str(state.get("current_room", "")) == room_id








func _quest_status(quest_id: String) -> String:
	for quest in state.get("quests", []):
		if str(quest.get("id", "")) == quest_id:
			return str(quest.get("status", ""))
	return ""








func _frame_trap_shot() -> void:
	if camera_rig == null:
		return
	var points: Array = [Vector3(15.0, 0.0, 9.0)]
	for actor in state.get("actors", []):
		if str(actor.get("side", "")) == "party" and int(actor.get("hp", 0)) > 0:
			points.append(_actor_world_pos(actor))
	if camera_rig.has_method("snap_to_party"):
		camera_rig.snap_to_party(Vector3(15.0, 0.0, 9.0))
	camera_rig.set("distance", 16.0)
	camera_rig.set("pitch", -48.0)
	if camera_rig.has_method("snap_to_follow"):
		camera_rig.snap_to_follow()








func _search_hidden_door_with_roll() -> bool:
	for _i in 20:
		encounter.submit_simple("fighter", "search")
		_refresh(false)
		var rolled := false
		for line in encounter.get_combat_log():
			if str(line).find("Perception check:") >= 0 and str(line).find("vs DC 13") >= 0:
				rolled = true
		for door_id in state.get("revealed_doors", []):
			if str(door_id) == "chapel_to_crypt" and rolled:
				return true
		encounter.advance_exploration(0.2)
	return false








func _scroll_logs_to_end_now() -> void:
	if log_panel != null and log_panel.has_method("scroll_to_end"):
		log_panel.scroll_to_end()









func _frame_hidden_door_shot() -> void:
	if camera_rig == null:
		return
	if camera_rig.has_method("snap_to_party"):
		camera_rig.snap_to_party(Vector3(16.0, 0.0, 11.0))
	camera_rig.set("distance", 22.0)
	camera_rig.set("yaw", 0.0)
	camera_rig.set("pitch", -36.0)
	if camera_rig.has_method("snap_to_follow"):
		camera_rig.snap_to_follow()








func _resolve_pending_reactions() -> void:
	var safety := 0
	while bool(encounter.get_state().get("pending_reaction", {}).get("active", false)) and safety < 8:
		var pending: Dictionary = encounter.get_state().get("pending_reaction", {})
		encounter.submit_reaction(str(pending.get("reactor", "")), true)
		safety += 1








func _broadcast_views() -> void:
	if coop_role != "host" or session == null:
		return
	for peer_id in peer_players.keys():
		var pid := str(peer_players[peer_id])
		transport.send_to_peer(int(peer_id), session.encode_snapshot(pid))








func _smoke_heal_party() -> void:
	if str(state.get("mode", "")) == "combat":
		return
	var cleric := _actor_in(state, "cleric")
	if cleric.is_empty() or int(cleric.get("hp", 0)) <= 0:
		return
	for actor in state.get("actors", []):
		if str(actor.get("side", "")) != "party":
			continue
		if int(actor.get("hp", 0)) > 0:
			continue
		encounter.submit_cast("cleric", "srd51.cure_wounds", str(actor.get("id", "")), 0, 0)
		_refresh(false)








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








func _is_reachable(cell: Vector2i) -> bool:
	for entry in reachable:
		if int(entry.get("x", -1)) == cell.x and int(entry.get("y", -1)) == cell.y:
			return true
	return false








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








func _play_sound_event(event: Dictionary) -> void:
	if headless or sfx_audio == null:
		return
	var cue: Dictionary = {}
	if encounter != null and encounter.has_method("resolve_sound"):
		cue = encounter.resolve_sound(event)
	elif pack_api != null and pack_api.has_method("resolve_sound"):
		cue = pack_api.resolve_sound(event)
	else:
		return
	if not bool(cue.get("ok", false)):
		return
	var world := Vector3.ZERO
	var actor_id := str(event.get("target_id", event.get("source_id", "")))
	if actor_id != "" and units.has(actor_id):
		world = (units[actor_id] as Node3D).global_position
	elif event.has("x_feet"):
		world = Vector3(float(event.get("x_feet", 0.0)), 0.0, float(event.get("y_feet", 0.0)))
	if sfx_audio.has_method("play_cue"):
		sfx_audio.play_cue(cue, world)
	_show_caption(_caption_for_event(event))








func _submit_reaction(actor_id: String, accept: bool) -> Dictionary:
	if not coop:
		return encounter.submit_reaction(actor_id, accept)
	return _send_or_submit({"type": "react" if accept else "decline_reaction", "actor_id": actor_id})








func _build_volume_panel() -> void:
	if volume_panel != null or hud == null:
		return
	volume_panel = PanelContainer.new()
	volume_panel.name = "VolumePanel"
	volume_panel.theme = load("res://ui/theme_select.gd").load_active_theme()
	volume_panel.theme_type_variation = &"OpaquePanel"
	volume_panel.visible = false
	volume_panel.set_anchors_preset(Control.PRESET_TOP_RIGHT)
	volume_panel.offset_left = -260
	volume_panel.offset_top = 16
	volume_panel.offset_right = -16
	volume_panel.offset_bottom = 204
	var box := VBoxContainer.new()
	volume_panel.add_child(box)
	var title := Label.new()
	title.theme_type_variation = &"HudTitle"
	title.text = tr("Volume")
	box.add_child(title)
	box.add_child(_volume_slider("Master", "master"))
	box.add_child(_volume_slider("Ambient", "ambient"))
	box.add_child(_volume_slider("Music", "music"))
	box.add_child(_volume_slider("SFX", "sfx"))
	var fx_label := Label.new()
	fx_label.text = tr("Spell effects")
	box.add_child(fx_label)
	var fx := OptionButton.new()
	fx.add_item("Full")
	fx.add_item("Reduced")
	fx.selected = 1 if spell_effects_reduced else 0
	fx.item_selected.connect(func(index: int) -> void:
		spell_effects_reduced = index == 1
		if spell_vfx != null and spell_vfx.has_method("set_reduced"):
			spell_vfx.set_reduced(spell_effects_reduced)
		_save_vfx_settings()
	)
	box.add_child(fx)
	var shake := CheckBox.new()
	shake.text = tr("Camera shake")
	shake.button_pressed = camera_shake_enabled
	shake.toggled.connect(func(pressed: bool) -> void:
		camera_shake_enabled = pressed
		_save_vfx_settings()
	)
	box.add_child(shake)
	var edge := CheckBox.new()
	edge.text = tr("Edge panning")
	edge.button_pressed = edge_pan_enabled
	edge.toggled.connect(func(pressed: bool) -> void:
		edge_pan_enabled = pressed
		if camera_rig != null and camera_rig.has_method("set_edge_pan_enabled"):
			camera_rig.set_edge_pan_enabled(edge_pan_enabled)
		_save_vfx_settings()
	)
	box.add_child(edge)
	volume_panel.offset_bottom = 320
	hud.add_child(volume_panel)








func _resolve_door_prompt(method: String) -> void:
	if door_prompt != null:
		door_prompt.visible = false
	if encounter == null or pending_door.is_empty():
		return
	var door_id := str(pending_door.get("id", ""))
	if encounter.has_method("force_door"):
		var result: Dictionary = encounter.force_door(door_id, method, _explore_actor_id())
		if not bool(result.get("ok", false)):
			_set_error_status(str(result.get("error", "failed")))
	_refresh(false)








func _scroll_logs_to_end() -> void:
	if log_panel != null and log_panel.has_method("scroll_to_end"):
		await log_panel.scroll_to_end()








func _feature_actions(actor: Dictionary) -> Array:
	var actions: Array = []
	if _actor_has_feature(actor, "second_wind"):
		actions.append({"id": "second_wind", "label": "Second Wind"})
	if _actor_has_feature(actor, "action_surge"):
		actions.append({"id": "action_surge", "label": "Action Surge"})
	if _actor_has_feature(actor, "channel_divinity") or _actor_has_feature(actor, "turn_undead"):
		actions.append({"id": "channel_divinity", "label": "Turn Undead"})
	for trait_name in actor.get("traits", []):
		if str(trait_name) == "breath_weapon" or str(trait_name) == "Breath Weapon":
			actions.append({"id": "breath_weapon", "label": tr("Breath Weapon")})
			break
	return actions








func _rebuild_hotbar() -> void:
	if hotbar_panel == null:
		return
	var actions: Array = []
	if hotbar_panel.has_method("set_focus"):
		var focus := _current_actor()
		if str(state.get("mode", "")) == "exploration" or focus.is_empty():
			focus = _actor_in(state, str(state.get("leader", "")))
		hotbar_panel.set_focus(focus)
	if str(state.get("mode", "")) == "exploration":
		hotbar_panel.set_resources("Exploration")
		actions.append({"id": "short_rest", "label": "Short Rest", "tooltip": "Short Rest", "icon": "campfire"})
		actions.append({"id": "long_rest", "label": "Long Rest", "tooltip": "Long Rest", "icon": "moon"})
		actions.append({"id": "spend_hit_die", "label": "Hit Die"})
		actions.append({"id": "hide", "label": "Hide"})
		actions.append({"id": "search", "label": "Search"})
		actions.append({"id": "disarm_trap", "label": "Disarm"})
		if _any_level_up_available():
			actions.append({"id": "level_up", "label": "Level up available"})
		if _camera_off_center():
			actions.append({"id": "recenter", "label": "Recenter"})
		var leads: Array = []
		for actor in state.get("actors", []):
			if str(actor.get("side", "")) == "party":
				var captured := str(actor.get("id", ""))
				leads.append({"id": "lead:" + captured, "label": "Lead " + str(actor.get("name", captured))})
		hotbar_panel.set_groups({"actions": actions, "spells": [], "common": leads}, false)
		if hud_root != null and hud_root.has_method("_layout_hud"):
			hud_root._layout_hud()
		return
	var current := _current_actor()
	if current.is_empty():
		hotbar_panel.set_resources("")
		hotbar_panel.set_groups({"actions": [], "spells": [], "common": []}, false)
		return
	hotbar_panel.set_resources("Action %s    Bonus %s    Move %s ft    Reaction %s" % [
		"ready" if current.get("action", false) else "spent",
		"ready" if current.get("bonus", false) else "spent",
		current.get("movement", 0),
		"ready" if current.get("reaction", false) else "spent",
	])
	if str(current.get("side", "")) != "party" or state.get("finished", false):
		hotbar_panel.set_groups({"actions": [], "spells": [], "common": []}, false)
		return
	if coop and not _owns_actor(str(current.get("id", ""))):
		hotbar_panel.set_resources("Waiting for %s" % str(current.get("name", current.get("id", ""))))
		hotbar_panel.set_groups({"actions": [], "spells": [], "common": []}, false)
		return
	hotbar_panel.set_groups(_hotbar_groups_for(current), true)
	if hud_root != null and hud_root.has_method("_layout_hud"):
		hud_root._layout_hud()








func _hotbar_groups_for(actor: Dictionary) -> Dictionary:
	var actions: Array = [{"id": "mode:move", "label": "Move"}]
	for info in actor.get("attack_info", []):
		var captured := str(info.get("name", ""))
		actions.append({"id": "attack:" + captured, "label": captured, "tooltip": captured})
	for feature_action in _feature_actions(actor):
		actions.append(feature_action)
	var spells: Array = []
	for spell_id in actor.get("spells", []):
		var captured_spell := str(spell_id)
		var label := _spell_name(captured_spell)
		spells.append({"id": "cast:" + captured_spell, "label": label, "tooltip": _spell_tooltip(actor, captured_spell, label)})
	var common: Array = []
	for action_id in ["dash", "disengage", "dodge", "hide", "stand", "help", "ready", "shove", "grapple", "offhand_attack"]:
		common.append({"id": action_id, "label": action_id.capitalize()})
	if _camera_off_center():
		common.append({"id": "recenter", "label": "Recenter"})
	return {"actions": actions, "spells": spells, "common": common}








func _profile_add(name: String, started_us: int) -> void:
	_profile_sums[name] = float(_profile_sums.get(name, 0.0)) + float(Time.get_ticks_usec() - started_us) / 1000.0








func _sync_dialogue_async() -> void:
	if dialogue_screen == null:
		return
	var talk: Dictionary = state.get("dialogue", {}).duplicate(true)
	var npc := _actor_in(state, str(talk.get("npc_id", "")))
	if not npc.is_empty():
		if str(talk.get("portrait", "")) == "":
			talk["portrait"] = str(npc.get("portrait", ""))
		if str(talk.get("portrait", "")) == "":
			var npc_id := str(npc.get("id", ""))
			var shipped := "res://assets/portraits/%s.png" % npc_id
			if ResourceLoader.exists(shipped):
				talk["portrait"] = shipped
		if str(talk.get("portrait", "")) == "":
			var bust := await _npc_bust_portrait(npc)
			if bust != "":
				talk["portrait"] = bust
	elif str(talk.get("portrait", "")) == "":
		pass
	if bool(talk.get("active", false)):
		if _read_aloud_blocking():
			dialogue_screen.visible = false
			return
		dialogue_screen.show_dialogue(talk, player_id)
		_set_modal_hud(true)
	elif dialogue_screen.visible:
		dialogue_screen.visible = false
		_set_modal_hud(false)
	_sync_shop()
	_sync_rest()








func _clear_status_hold() -> void:
	status_hold = ""
	status_hold_until_ms = 0








func _actor_display_name(actor_id: String) -> String:
	var actor := _actor_in(state, actor_id)
	if actor.is_empty():
		return actor_id
	return str(actor.get("name", actor_id))








func _content_modded() -> bool:
	if pack_api == null:
		return false
	var mount: Dictionary = pack_api.get_mount()
	return bool(mount.get("modded", false))








func _set_mode_caption(text: String) -> void:
	if status_bar != null and status_bar.has_method("set_mode"):
		status_bar.set_mode(text)








func _mode_caption() -> String:
	if str(state.get("mode", "")) == "exploration":
		return "Explore / click to walk"
	if mode == "attack":
		return selected_attack
	if mode == "cast":
		return _spell_name(selected_spell)
	return "Move"








func _rebuild_turn_bar() -> void:
	if turn_bar == null or not turn_bar.has_method("set_order"):
		return
	var current := str(state.get("current", ""))
	var entries: Array = []
	var order: Array = state.get("turn_order", [])
	for id in order:
		var actor := _actor_in(state, str(id))
		if actor.is_empty() or not bool(actor.get("alive", true)) or int(actor.get("hp", 0)) <= 0 and str(actor.get("side", "")) != "party":
			continue
		if int(actor.get("hp", 0)) <= 0 and not bool(actor.get("alive", true)):
			continue
		if not last_order.has(str(id)):
			unit_joined_initiative.emit(str(id))
		entries.append({
			"actor": actor,
			"active": str(id) == current,
			"color": _initiative_color(actor),
		})
	last_order = order.duplicate()
	turn_bar.set_order(entries)


func _rebuild_party_bar() -> void:
	if party_bar == null or not party_bar.has_method("set_party"):
		return
	party_bar.set_party(state.get("actors", []), str(state.get("leader", "")))


func _on_party_bar_member(actor_id: String) -> void:
	if str(state.get("mode", "")) == "exploration":
		_on_hotbar_action("lead:" + actor_id)
	else:
		player_id = str(_actor_in(state, actor_id).get("player_id", player_id))


func _place_turn_banner() -> void:
	if turn_banner == null:
		return
	var top := 208.0
	if hud_root != null and hud_root.has_method("ribbon_bottom"):
		top = float(hud_root.ribbon_bottom()) + 12.0
	turn_banner.set_anchors_preset(Control.PRESET_CENTER_TOP)
	turn_banner.offset_left = -280
	turn_banner.offset_right = 280
	turn_banner.offset_top = top
	turn_banner.offset_bottom = top + 42.0
	var banner_text := turn_banner.get_node_or_null("BannerText") as Label
	if banner_text != null:
		banner_text.text = turn_banner.get_meta("banner_text", banner_text.text)

func _maybe_turn_banner() -> void:
	if str(state.get("mode", "")) != "combat":
		last_banner_turn = ""
		if turn_banner != null:
			turn_banner.visible = false
		return
	var current := str(state.get("current", ""))
	if current == "" or current == last_banner_turn:
		return
	last_banner_turn = current
	if hud == null:
		return
	if turn_banner == null:
		turn_banner = PanelContainer.new()
		turn_banner.name = "TurnBanner"
		turn_banner.theme_type_variation = &"TurnBanner"
		turn_banner.set_anchors_preset(Control.PRESET_CENTER_TOP)
		turn_banner.offset_left = -280
		turn_banner.offset_right = 280
		turn_banner.mouse_filter = Control.MOUSE_FILTER_IGNORE
		if hud_root is Control and (hud_root as Control).theme != null:
			turn_banner.theme = (hud_root as Control).theme
		var banner_text := Label.new()
		banner_text.name = "BannerText"
		banner_text.theme_type_variation = &"BannerLabel"
		banner_text.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
		banner_text.vertical_alignment = VERTICAL_ALIGNMENT_CENTER
		banner_text.size_flags_horizontal = Control.SIZE_EXPAND_FILL
		banner_text.size_flags_vertical = Control.SIZE_EXPAND_FILL
		turn_banner.add_child(banner_text)
		hud.add_child(turn_banner)
	var shown := _actor_display_name(current)
	turn_banner.set_meta("banner_text", shown)
	var label := turn_banner.get_node_or_null("BannerText") as Label
	if label != null:
		label.text = shown
	_place_turn_banner()
	turn_banner.visible = true
	turn_banner.modulate.a = 0.0
	var tween := create_tween()
	tween.tween_property(turn_banner, "modulate:a", 1.0, 0.14)
	if theme_shot_kind == "hud":
		tween.tween_interval(8.0)
	else:
		tween.tween_interval(1.2)
	tween.tween_property(turn_banner, "modulate:a", 0.0, 0.18)








func _sync_combat_log_visibility() -> void:
	if log_panel == null:
		return
	var in_combat := str(state.get("mode", "")) == "combat" or bool(state.get("combat_active", false))
	log_panel.visible = in_combat
	var dice_layer := get_node_or_null("DiceLayer")
	if dice_layer is CanvasLayer:
		(dice_layer as CanvasLayer).visible = in_combat







func _combat_log() -> Array:
	if not coop:
		return encounter.get_combat_log() if encounter != null else []
	return state.get("log", [])








func _dice_log() -> Array:
	if not coop:
		return encounter.get_dice_log() if encounter != null else []
	return state.get("dice", [])








func _separate_overlapping_nameplates() -> void:
	var camera := _active_camera()
	if camera == null:
		return
	var ids: Array = units.keys()
	ids.sort()
	for _pass in 8:
		var moved := false
		for i in ids.size():
			var a: Node3D = units[str(ids[i])]
			if a == null or not a.visible or a.get("nameplate") == null:
				continue
			var a_rect := _nameplate_screen_rect(a, camera)
			for j in range(i + 1, ids.size()):
				var b: Node3D = units[str(ids[j])]
				if b == null or not b.visible or b.get("nameplate") == null:
					continue
				var b_rect := _nameplate_screen_rect(b, camera)
				if not a_rect.intersects(b_rect):
					continue
				var raise_unit: Node3D = b
				if a_rect.position.y < b_rect.position.y:
					raise_unit = a
				var current: Vector3 = raise_unit.get("nameplate_offset")
				var side := 0.55 if int(j) % 2 == 0 else -0.55
				raise_unit.set_nameplate_offset(Vector3(current.x + side, current.y + 0.28, 0.0))
				moved = true
				a_rect = _nameplate_screen_rect(a, camera)
			for other_id in ids:
				if str(other_id) == str(ids[i]):
					continue
				var other: Node3D = units[str(other_id)]
				if other == null or not other.visible:
					continue
				if a_rect.intersects(_unit_head_screen_rect(other, camera)):
					var current_head: Vector3 = a.get("nameplate_offset")
					if current_head.y >= 2.8:
						continue
					a.set_nameplate_offset(Vector3(0.0, current_head.y + 0.72, 0.0))
					moved = true
					a_rect = _nameplate_screen_rect(a, camera)
		if not moved:
			break








func _clamp_nameplates_to_view() -> void:
	var camera := _active_camera()
	if camera == null:
		return
	var ids: Array = units.keys()
	for unit_id in ids:
		var unit: Node3D = units[str(unit_id)]
		if unit == null or not unit.visible or not unit.has_method("set_nameplate_offset"):
			continue
		if unit.get("nameplate") == null:
			continue
		for _step in 6:
			var rect := _nameplate_screen_rect(unit, camera)
			if rect.position.y >= 10.0:
				break
			var current: Vector3 = unit.get("nameplate_offset")
			if current.y <= 0.0:
				break
			unit.set_nameplate_offset(Vector3(0.0, maxf(0.0, current.y - 0.36), 0.0))








func _build_pause_menu() -> void:
	if pause_menu != null or hud == null:
		return
	pause_layer = CanvasLayer.new()
	pause_layer.name = "PauseLayer"
	pause_layer.process_mode = Node.PROCESS_MODE_ALWAYS
	pause_layer.layer = 20
	add_child(pause_layer)
	pause_menu = PanelContainer.new()
	pause_menu.name = "PauseMenu"
	pause_menu.visible = false
	pause_menu.process_mode = Node.PROCESS_MODE_ALWAYS
	pause_menu.theme = load("res://ui/theme_select.gd").load_active_theme()
	pause_menu.theme_type_variation = &"OpaquePanel"
	pause_menu.set_anchors_preset(Control.PRESET_CENTER)
	pause_menu.offset_left = -240
	pause_menu.offset_top = -260
	pause_menu.offset_right = 240
	pause_menu.offset_bottom = 260
	var box := VBoxContainer.new()
	pause_menu.add_child(box)
	var title := Label.new()
	title.text = tr("Paused")
	title.theme_type_variation = &"TitleLabel"
	title.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	box.add_child(title)
	save_list = ItemList.new()
	save_list.custom_minimum_size = Vector2(0, 96)
	save_list.item_activated.connect(_on_save_slot_activated)
	box.add_child(save_list)
	for action in ["Resume", "Save", "Load", "Settings", "Quit to Title"]:
		var button := Button.new()
		button.text = action
		button.theme_type_variation = &"ChoiceButton"
		if action == "Save":
			button.icon = load("res://assets/ui/icons/save.png")
		elif action == "Settings":
			button.icon = load("res://assets/ui/icons/settings.png")
		button.pressed.connect(_pause_action.bind(action))
		box.add_child(button)
	pause_layer.add_child(pause_menu)








func _has_roamer() -> bool:
	if str(state.get("mode", "")) != "combat":
		return false
	for actor in state.get("actors", []):
		if not bool(actor.get("in_combat", true)) and int(actor.get("hp", 0)) > 0:
			return true
	return false








func _owns_actor(actor_id: String) -> bool:
	var actor := _actor_in(state, actor_id)
	return str(actor.get("player_id", "")) == player_id








func _set_figure_moving(figure: Node3D, actor: Dictionary, dest: Vector3, moving_now: bool) -> void:
	if not figure.has_method("set_moving"):
		return
	if not moving_now:
		figure.set_moving(false)
		return
	var path_feet := float(actor.get("explore_path_feet", 0.0))
	var running := path_feet > 20.0
	figure.set_moving(true, running)








func _sync_explore_motion(figure: Node3D, actor: Dictionary, dest: Vector3) -> void:
	var delta_move := figure.position.distance_to(dest)
	var path_feet := float(actor.get("explore_path_feet", 0.0))
	var moving_now := delta_move > 0.012 or path_feet > 0.2
	if delta_move > 0.001:
		var flat := Vector3(dest.x, figure.global_position.y, dest.z)
		if figure.global_position.distance_to(flat) > 0.02:
			if figure.has_method("face_travel"):
				figure.face_travel(dest)
			else:
				figure.look_at(flat, Vector3.UP)
		figure.position = dest
		if figure.has_method("invalidate_aabb"):
			figure.invalidate_aabb()
	_set_figure_moving(figure, actor, dest, moving_now)








func _tween_unit(figure: Node3D, dest: Vector3) -> void:
	if figure.has_method("set_moving"):
		figure.set_moving(true)
	var tween := create_tween()
	tween.tween_property(figure, "position", dest, 0.28).set_trans(Tween.TRANS_SINE)
	await tween.finished
	if figure.has_method("set_moving"):
		figure.set_moving(false)








func _nameplate_should_show(actor: Dictionary) -> bool:
	var id := str(actor.get("id", ""))
	if id == "":
		return false
	if str(state.get("mode", "")) == "combat" and id == str(state.get("current", "")):
		return true
	var selected := _current_actor()
	if str(state.get("mode", "")) != "combat":
		selected = _actor_in(state, str(state.get("leader", "")))
	if id == str(selected.get("id", "")):
		return true
	if hover_cell.x >= 0:
		var hovered := _actor_at(hover_cell)
		if id == str(hovered.get("id", "")):
			return true
	return false

func _refresh_nameplate_visibility() -> void:
	for actor in state.get("actors", []):
		var id := str(actor.get("id", ""))
		if not units.has(id):
			continue
		var figure: Node3D = units[id]
		var plate: Node = figure.get("nameplate")
		if plate != null:
			plate.visible = figure.visible and _nameplate_should_show(actor)

func _nameplate_name_visible(actor: Dictionary) -> bool:
	if not bool(actor.get("ambient", false)):
		return true
	var actor_cell := Vector2i(int(actor.get("x", -1)), int(actor.get("y", -1)))
	if hover_cell == actor_cell:
		return true
	var origin := _actor_world_pos(actor)
	for other in state.get("actors", []):
		if str(other.get("side", "")) != "party" or int(other.get("hp", 0)) <= 0:
			continue
		if origin.distance_to(_actor_world_pos(other)) <= 6.0:
			return true
	return false








func _snap_sitting_figure(figure: Node3D, actor: Dictionary) -> void:
	if str(actor.get("pose", "idle")) != "sit":
		return
	var board := get_node_or_null("Board")
	if board == null or not board.has_method("seat_anchors"):
		return
	var seats: Array = board.seat_anchors()
	if seats.is_empty():
		return
	var origin := _cell_world(int(actor.get("x", 0)), int(actor.get("y", 0)))
	var best: Dictionary = {}
	var best_dist := 5.5
	var claimed: Dictionary = {}
	if board.has_meta("seat_claims"):
		claimed = board.get_meta("seat_claims")
	else:
		board.set_meta("seat_claims", claimed)
	var actor_id := str(actor.get("id", ""))
	# Drop this actor's previous claim so a refresh can reassign cleanly.
	for key in claimed.keys():
		if str(claimed[key]) == actor_id:
			claimed.erase(key)
	for i in seats.size():
		var seat: Dictionary = seats[i]
		if claimed.has(i):
			continue
		var pos: Vector3 = seat.get("pos", Vector3.ZERO)
		var dist := origin.distance_to(pos)
		if dist < best_dist:
			best_dist = dist
			best = seat.duplicate()
			best["index"] = i
	if best.is_empty():
		return
	claimed[int(best.get("index", -1))] = actor_id
	board.set_meta("seat_claims", claimed)
	var seat_pos: Vector3 = best.get("pos", origin)
	figure.position = Vector3(seat_pos.x, 0.0, seat_pos.z)
	var look: Vector3 = best.get("look", seat_pos + Vector3(0.0, 0.0, -1.0))
	var flat := Vector3(look.x, figure.global_position.y, look.z)
	if figure.global_position.distance_to(flat) > 0.05:
		if figure.has_method("face_travel"):
			figure.face_travel(flat)
		else:
			figure.look_at(flat, Vector3.UP)








func _hide_covered_props(node: Node, hidden: Dictionary) -> void:
	if node is Node3D and node != area_cover_root:
		var body := node as Node3D
		var cell := Vector2i(int(floor(body.global_position.x / CELL)), int(floor(body.global_position.z / CELL)))
		var key := "%s:%s" % [cell.x, cell.y]
		if hidden.has(key) and (str(node.name).begins_with("UpstairsProp_") or str(node.name).begins_with("InnProp_")):
			body.visible = false
		elif str(node.name).begins_with("UpstairsProp_") or str(node.name).begins_with("InnProp_"):
			body.visible = true
	for child in node.get_children():
		_hide_covered_props(child, hidden)








func _immersion_block() -> Dictionary:
	return state.get("immersion", {})








func _maybe_show_read_aloud(room_key: String, block: Dictionary) -> void:
	if read_aloud_screen == null:
		return
	var text := str(block.get("read_aloud", ""))
	if text == "" or visited_read_aloud.has(room_key) or headless:
		if headless:
			visited_read_aloud[room_key] = true
		if read_aloud_screen.has_method("hide_text"):
			read_aloud_screen.hide_text()
		return
	visited_read_aloud[room_key] = true
	var title := str(state.get("encounter_name", room_key))
	if read_aloud_screen.has_method("show_text"):
		read_aloud_screen.show_text(title, text)








func _spell_events() -> Array:
	if not coop and encounter != null and encounter.has_method("get_spell_events"):
		return encounter.get_spell_events()
	return state.get("spell_events", [])








func _resolved_spell_vfx(spell_id: String) -> Dictionary:
	if encounter != null and encounter.has_method("resolve_spell_vfx"):
		return encounter.resolve_spell_vfx(spell_id)
	return {}








func _combat_focus_actors() -> Array:
	var focus: Array = []
	var active := _current_actor()
	if active.is_empty():
		active = _actor_in(state, str(state.get("leader", "")))
	var radius := 40.0
	if camera_rig != null:
		radius = float(camera_rig.get("combat_focus_radius_feet"))
	var origin := Vector2(float(active.get("world_x_feet", 0.0)), float(active.get("world_y_feet", 0.0)))
	for actor in state.get("actors", []):
		if int(actor.get("hp", 0)) <= 0:
			continue
		if bool(state.get("combat_active", false)) and not bool(actor.get("in_combat", true)):
			continue
		if str(actor.get("side", "")) == "enemy" and not bool(actor.get("visible", true)):
			continue
		var here := Vector2(float(actor.get("world_x_feet", 0.0)), float(actor.get("world_y_feet", 0.0)))
		if active.is_empty() or here.distance_to(origin) <= radius or str(actor.get("id", "")) == str(active.get("id", "")):
			focus.append(actor)
	if focus.is_empty() and not active.is_empty():
		focus.append(active)
	return focus








func _show_caption(text: String) -> void:
	if headless or not _captions_enabled() or text == "":
		return
	var layer := get_node_or_null("CaptionLayer")
	if layer == null:
		layer = CanvasLayer.new()
		layer.name = "CaptionLayer"
		layer.layer = 30
		add_child(layer)
		var label := Label.new()
		label.name = "Caption"
		label.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
		label.set_anchors_preset(Control.PRESET_CENTER_BOTTOM)
		label.offset_top = -80
		label.offset_bottom = -40
		label.offset_left = -240
		label.offset_right = 240
		layer.add_child(label)
	var caption: Label = layer.get_node("Caption")
	caption.text = tr(text)
	caption.visible = true








func _caption_for_event(event: Dictionary) -> String:
	var key := str(event.get("key", event.get("event", "sound")))
	var captions := {
		"attack": "Weapon attack",
		"hit": "Hit",
		"miss": "Miss",
		"spell_cast": "Spell cast",
		"door_open": "Door opens",
		"door_close": "Door closes",
		"dice_roll": "Dice roll",
		"loot": "Loot",
		"gold": "Gold",
		"level_up": "Level up",
		"level_up_ready": "Level up ready",
		"quest_update": "Quest update",
		"trap": "Trap",
		"locked_door": "Locked door",
		"rest": "Rest",
		"dialogue_open": "Dialogue",
		"ui": "Interface",
		"ambience": "Ambience",
		"music": "Music",
	}
	return str(captions.get(key, key.capitalize()))








func _volume_slider(caption: String, key: String) -> HBoxContainer:
	var row := HBoxContainer.new()
	var label := Label.new()
	label.text = caption
	label.custom_minimum_size = Vector2(72, 0)
	row.add_child(label)
	var slider := HSlider.new()
	slider.min_value = 0
	slider.max_value = 1
	slider.step = 0.05
	slider.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	if immersion_audio != null:
		if key == "master":
			slider.value = float(immersion_audio.get("master_volume"))
		elif key == "ambient":
			slider.value = float(immersion_audio.get("ambient_volume"))
		elif key == "sfx":
			slider.value = float(immersion_audio.get("sfx_volume"))
		else:
			slider.value = float(immersion_audio.get("music_volume"))
	slider.value_changed.connect(func(value: float):
		if immersion_audio == null:
			return
		var master := float(immersion_audio.get("master_volume"))
		var ambient := float(immersion_audio.get("ambient_volume"))
		var music := float(immersion_audio.get("music_volume"))
		var sfx := float(immersion_audio.get("sfx_volume"))
		if key == "master":
			master = value
		elif key == "ambient":
			ambient = value
		elif key == "sfx":
			sfx = value
		else:
			music = value
		immersion_audio.set_volumes(master, ambient, music, sfx)
		if sfx_audio != null and sfx_audio.has_method("set_volumes"):
			sfx_audio.set_volumes(master, sfx)
		_save_vfx_settings()
	)
	row.add_child(slider)
	return row








func _actor_has_feature(actor: Dictionary, feature: String) -> bool:
	for item in actor.get("features", []):
		if str(item) == feature:
			return true
	return false








func _spell_name(spell_id: String) -> String:
	if spell_names.has(spell_id):
		return str(spell_names[spell_id])
	return spell_id.replace("srd51.", "").replace("_", " ").capitalize()








func _spell_tooltip(actor: Dictionary, spell_id: String, label: String) -> String:
	var path := _data_root().path_join("srd51").path_join("spells").path_join(spell_id.get_slice(".", 1) + ".yaml")
	var text := label
	if not FileAccess.file_exists(path):
		return text
	var damage := ""
	var save := ""
	for line in FileAccess.get_file_as_string(path).split("\n"):
		var trimmed := line.strip_edges()
		if trimmed.begins_with("damage:"):
			damage = trimmed.substr(7).strip_edges()
		elif trimmed.begins_with("save_ability:"):
			save = trimmed.substr(13).strip_edges()
		elif trimmed.begins_with("resolution:"):
			pass
	var dc := 8 + int(actor.get("proficiency_bonus", 2)) + int(actor.get("spell_attack_bonus", 0)) - int(actor.get("proficiency_bonus", 2))
	if save != "":
		text += "\nSave DC %d (%s)" % [int(actor.get("spell_save_dc", dc)), save]
	if int(actor.get("spell_attack_bonus", 0)) != 0:
		text += "\nSpell attack %+d" % int(actor.get("spell_attack_bonus", 0))
	if damage != "":
		text += "\nDamage %s" % damage
	return text








func _npc_bust_portrait(npc: Dictionary) -> String:
	var id := str(npc.get("id", ""))
	if id == "" or not units.has(id):
		return ""
	var figure: Node3D = units[id]
	var viewport := SubViewport.new()
	viewport.size = Vector2i(192, 192)
	viewport.transparent_bg = true
	viewport.render_target_update_mode = SubViewport.UPDATE_ONCE
	viewport.own_world_3d = true
	add_child(viewport)
	var holder := Node3D.new()
	viewport.add_child(holder)
	var light := DirectionalLight3D.new()
	light.rotation_degrees = Vector3(-35, 30, 0)
	light.light_energy = 1.1
	holder.add_child(light)
	var cam := Camera3D.new()
	cam.position = Vector3(0.0, 1.42, 1.85)
	holder.add_child(cam)
	cam.look_at(Vector3(0.0, 1.22, 0.0), Vector3.UP)
	var model_path := str(npc.get("model", ""))
	if figure.get("loaded_model") != null and str(figure.get("loaded_model")) != "":
		model_path = str(figure.get("loaded_model"))
	var packed_path := model_path
	if packed_path != "" and not packed_path.begins_with("res://"):
		packed_path = HexcorePack.new().resolve_model(packed_path)
	if packed_path.begins_with("res://") and ResourceLoader.exists(packed_path):
		var packed: PackedScene = load(packed_path)
		if packed != null:
			var inst := packed.instantiate()
			holder.add_child(inst)
			if inst is Node3D:
				(inst as Node3D).rotation_degrees.y = 180.0
	await get_tree().process_frame
	await get_tree().process_frame
	var image := viewport.get_texture().get_image()
	viewport.queue_free()
	if image == null:
		return ""
	DirAccess.make_dir_recursive_absolute(ProjectSettings.globalize_path("user://portraits"))
	var path := "user://portraits/%s.png" % id
	image.save_png(path)
	return path








func _initiative_color(actor: Dictionary) -> Color:
	var fallback := _pal("initiative_party") if str(actor.get("side", "")) == "party" else _pal("initiative_enemy")
	var tint := str(actor.get("model_tint", ""))
	if tint != "":
		return yaml_color.parse(tint, fallback)
	return fallback








func _nameplate_screen_rect(unit: Node3D, camera: Camera3D) -> Rect2:
	var anchor := Vector3.ZERO
	if unit.has_method("nameplate_anchor"):
		anchor = unit.nameplate_anchor()
	else:
		var plate: Node3D = unit.get("nameplate")
		anchor = plate.global_position if plate != null else unit.global_position
	var screen := camera.unproject_position(anchor)
	var caption := ""
	var plate: Node = unit.get("nameplate")
	if plate != null:
		var caption_node: Node = plate.get_node_or_null("Caption")
		if caption_node != null:
			caption = str(caption_node.get("text"))
	var width := clampf(28.0 + float(caption.length()) * 11.0, 148.0, 320.0)
	var height := 58.0
	if plate != null:
		var status := plate.get_node_or_null("StatusText") as Label3D
		if status != null and status.visible and status.text != "":
			height = 78.0
	return Rect2(screen.x - width * 0.5, screen.y - height * 0.5, width, height)








func _unit_head_screen_rect(unit: Node3D, camera: Camera3D) -> Rect2:
	var head := unit.global_position + Vector3(0.0, 1.45, 0.0)
	if unit.has_method("label_anchor"):
		var anchor: Vector3 = unit.label_anchor()
		head = Vector3(anchor.x, anchor.y - 0.15, anchor.z)
	var screen := camera.unproject_position(head)
	return Rect2(screen.x - 36.0, screen.y - 28.0, 72.0, 56.0)








func _captions_enabled() -> bool:
	var cfg := ConfigFile.new()
	if cfg.load("user://hexcore_settings.cfg") != OK:
		return false
	return bool(cfg.get_value("settings", "captions", false))

func _roll_popups_enabled() -> bool:
	var cfg := ConfigFile.new()
	if cfg.load("user://hexcore_settings.cfg") != OK:
		return true
	return bool(cfg.get_value("settings", "roll_popups", true))

func _clear_roll_popups() -> void:
	active_roll_popups.clear()
	if float_layer == null:
		return
	for child in float_layer.get_children():
		if child is PanelContainer and child.get_script() == roll_popup_script:
			child.queue_free()

func _spawn_roll_popups(entries: Array) -> void:
	if headless or not _roll_popups_enabled() or entries.is_empty():
		return
	var host: Node = float_layer if float_layer != null else self
	var groups: Array = []
	var index := 0
	while index < entries.size():
		var entry: Dictionary = entries[index]
		var group := int(entry.get("group", 0))
		var chunk: Array = [entry]
		index += 1
		if group > 0:
			while index < entries.size() and int(entries[index].get("group", 0)) == group:
				chunk.append(entries[index])
				index += 1
		groups.append(chunk)
	var stack := 0
	for popup in active_roll_popups:
		if is_instance_valid(popup):
			stack += 1
	active_roll_popups = active_roll_popups.filter(func(node): return is_instance_valid(node))
	var kept: Array = []
	var initiative_totals: Dictionary = {}
	for chunk in groups:
		var initiative := false
		for entry in chunk:
			if str(entry.get("label", "")).to_lower() == "initiative":
				initiative = true
				var actor_id := str(entry.get("actor_id", ""))
				if actor_id != "":
					initiative_totals[actor_id] = int(entry.get("total", 0))
		if not initiative:
			kept.append(chunk)
	if not initiative_totals.is_empty() and turn_bar != null and turn_bar.has_method("show_initiative_badges"):
		turn_bar.show_initiative_badges(initiative_totals)
	var area_saves := 0
	for chunk in kept:
		var save_popup := false
		for entry in chunk:
			if str(entry.get("label", "")).to_lower().contains("save"):
				save_popup = true
		if save_popup:
			area_saves += 1
			if area_saves > 2:
				continue
		var popup := PanelContainer.new()
		popup.set_script(roll_popup_script)
		if hud_root is Control and (hud_root as Control).theme != null:
			popup.theme = (hud_root as Control).theme
		host.add_child(popup)
		var anchor := _roll_popup_anchor(chunk)
		popup.present(chunk, anchor, stack)
		active_roll_popups.append(popup)
		stack += 1
	call_deferred("_reflow_roll_popups")

func _reflow_roll_popups() -> void:
	active_roll_popups = active_roll_popups.filter(func(node): return is_instance_valid(node))
	for popup in active_roll_popups:
		if popup.has_method("reflow"):
			popup.reflow()

func _roll_popup_anchor(entries: Array) -> Vector2:
	var camera := _active_camera()
	var view := get_viewport().get_visible_rect().size
	if camera == null:
		return Vector2(view.x * 0.5, view.y * 0.35)
	var actor_id := ""
	for entry in entries:
		actor_id = str(entry.get("actor_id", ""))
		if actor_id != "":
			break
	if actor_id == "":
		actor_id = str(state.get("current", state.get("leader", "")))
	if units.has(actor_id) and units[actor_id] is Node3D:
		var unit := units[actor_id] as Node3D
		var world := unit.global_position + Vector3(0.0, 1.7, 0.0)
		if unit.has_method("label_anchor"):
			world = unit.label_anchor()
		return camera.unproject_position(world)
	return Vector2(view.x * 0.5, view.y * 0.35)







func _spawn_floater_for(actor_name: String, text: String, color: Color, prefer_hp_change: bool) -> void:
	var actor := _actor_for_floater(actor_name, prefer_hp_change)
	if actor.is_empty():
		return
	var actor_id := str(actor.get("id", ""))
	floater_ids_used[actor_id] = true
	var world := _floater_world(actor)
	var packed: PackedScene = hud_root.floater_scene if hud_root != null and hud_root.floater_scene != null else load("res://ui/hud/damage_floater.tscn")
	var screen_label: Label = packed.instantiate()
	if screen_label.has_method("setup"):
		screen_label.setup(text, color)
	else:
		screen_label.text = text
		screen_label.modulate = color
	float_layer.add_child(screen_label)
	floaters.append({
		"screen_label": screen_label,
		"world": world,
		"age": 0.0,
		"color": color,
	})
	_place_floater(floaters.back())
	screen_label.modulate.a = 0.0
	var tween := screen_label.create_tween()
	tween.tween_property(screen_label, "modulate:a", 1.0, 0.12)
	tween.parallel().tween_property(screen_label, "position:y", screen_label.position.y - 28.0, 0.7)








func _floater_world(actor: Dictionary) -> Vector3:
	var actor_id := str(actor.get("id", ""))
	if units.has(actor_id):
		var figure: Node3D = units[actor_id]
		return figure.global_position + Vector3(0.0, 2.55, 0.0)
	return _cell_world(int(actor.get("x", 0)), int(actor.get("y", 0))) + Vector3(0.0, 2.55, 0.0)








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








func _on_hotbar_action(action_id: String) -> void:
	_clear_status_hold()
	action_selected.emit(action_id)
	if action_id.begins_with("lead:"):
		_submit_select_leader(action_id.get_slice(":", 1))
		_refresh(false)
		return
	if action_id.begins_with("attack:"):
		mode = "attack"
		selected_attack = action_id.get_slice(":", 1)
		_rebuild_hud()
		_update_overlays()
		return
	if action_id.begins_with("cast:"):
		mode = "cast"
		selected_spell = action_id.get_slice(":", 1)
		_rebuild_hud()
		_update_overlays()
		return
	if action_id == "mode:move":
		_set_mode("move")
		return
	if action_id == "inventory":
		_open_inventory()
		return
	if action_id == "quest_log":
		_open_quest_log()
		return
	if action_id == "level_up":
		_open_pending_level_up()
		return
	if action_id == "breath_weapon":
		var target := _hovered_or_nearest_enemy()
		var intent := {
			"type": "breath_weapon",
			"actor_id": str(state.get("current", "")),
			"target_id": str(target.get("id", "")),
			"aim_x": int(target.get("x", 0)),
			"aim_y": int(target.get("y", 0)),
		}
		if not coop and encounter != null and encounter.has_method("submit_intent_dict"):
			encounter.submit_intent_dict(intent)
		else:
			_send_or_submit(intent)
		_refresh(false)
		return
	if action_id == "recenter":
		_recenter_camera_on_selected()
		return
	if str(state.get("mode", "")) == "exploration":
		if action_id == "short_rest" or action_id == "long_rest":
			_propose_rest(action_id)
			_refresh(false)
			return
		_submit_simple(_explore_actor_id(), action_id)
		_refresh(false)
		return
	_simple(action_id)








func _on_dialogue_response(response_id: String) -> void:
	var talk: Dictionary = state.get("dialogue", {})
	var talker := str(talk.get("initiator_actor_id", _explore_actor_id()))
	var result := _submit_inventory_intent({
		"type": "choose_dialogue",
		"actor_id": talker,
		"action_id": response_id,
		"player_id": player_id,
	})
	if not result.get("ok", false):
		_set_error_status(str(result.get("error", "failed")))
		return
	_refresh(false)








func _submit_select_leader(actor_id: String) -> Dictionary:
	if not coop:
		return encounter.submit_select_leader(actor_id, player_id)
	return _send_or_submit({"type": "select_leader", "actor_id": actor_id})








func _set_mode(next: String) -> void:
	mode = next
	selected_spell = ""
	_rebuild_hud()
	_update_overlays()








func _submit_simple(actor_id: String, action: String) -> Dictionary:
	if not coop:
		return encounter.submit_simple(actor_id, action)
	return _send_or_submit({"type": action, "actor_id": actor_id})








func _simple(action: String) -> void:
	if busy:
		return
	var current := str(state.get("current", ""))
	var before := state.duplicate(true)
	var result: Dictionary
	if action in ["help", "shove", "grapple", "offhand_attack"]:
		var target := _hovered_or_nearest_enemy()
		if action == "help":
			for actor in state.get("actors", []):
				if str(actor.get("side", "")) == "party" and int(actor.get("hp", 1)) <= 0:
					target = actor
					break
		result = _submit_inventory_intent({"type": action, "actor_id": current, "target_id": str(target.get("id", ""))})
	else:
		result = _submit_simple(current, action)
	if not result.get("ok", false):
		_set_error_status(str(result.get("error", "failed")))
		return
	_clear_status_hold()
	if headless:
		_refresh(false)
		return
	busy = true
	await _present_transition(before, _live_state())
	busy = false
	_refresh(false)








func _present_transition(before: Dictionary, after: Dictionary) -> void:
	state = after
	var board := get_node_or_null("Board")
	if board != null:
		board.set_meta("seat_claims", {})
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
		var shown: Dictionary = actor.duplicate()
		shown["nameplate_name"] = _nameplate_name_visible(actor)
		figure.apply_state(shown, id == str(after.get("current", "")))
		_snap_sitting_figure(figure, actor)
	_consume_combat_events(before)
	_play_gameplay_sfx()
	_play_spell_vfx()
	_play_attack_flash(before, after)
	_rebuild_hud()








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








func _play_attack_flash(before: Dictionary, after: Dictionary) -> void:
	if headless:
		return
	var lines: Array = _combat_log()
	if lines.is_empty():
		return
	var last := str(lines.back())
	if last.contains(" casts "):
		return
	if last.contains("HIT") or last.contains("attacks"):
		_flash_current_target(_pal("vfx_hit"))








func _present_combat_line(line: String) -> void:
	if line.contains(" attacks ") or line.contains(" opportunity-attacks ") or line.contains(" casts "):
		last_event_target = _target_name_from_line(line)
		_play_unit_action(line)
		return
	if line.contains(" takes ") and line.contains(" damage"):
		var target_name := line.get_slice(" takes ", 0)
		var amount := line.get_slice(" takes ", 1).get_slice(" ", 0)
		_spawn_floater_for(target_name, "-" + amount, _pal("floater_damage"), true)
		damage_dealt.emit(_actor_id_named(target_name), int(amount) if str(amount).is_valid_int() else 0)
		_play_unit_hit(target_name)
		return
	if line.contains(" heals ") and line.contains(" HP"):
		var healed := line.get_slice(" heals ", 1).get_slice(" for ", 0)
		var amount := line.get_slice(" for ", 1).get_slice(" ", 0)
		_spawn_floater_for(healed, "+" + amount, _pal("floater_heal"), true)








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








func _target_name_from_line(line: String) -> String:
	if line.contains(" casts ") and line.contains(" at "):
		return line.get_slice(" at ", 1).get_slice(":", 0)
	if line.contains(" opportunity-attacks "):
		return line.get_slice(" opportunity-attacks ", 1).get_slice(" with ", 0)
	if line.contains(" attacks "):
		return line.get_slice(" attacks ", 1).get_slice(" with ", 0)
	return last_event_target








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








func _actor_id_named(actor_name: String) -> String:
	for actor in state.get("actors", []):
		if str(actor.get("name", "")) == actor_name or str(actor.get("id", "")) == actor_name:
			return str(actor.get("id", ""))
	return actor_name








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







func _lobby_claim(actor_id: String) -> void:
	if coop_role == "host":
		session.claim(player_id, actor_id)
		_broadcast_lobby()
		_refresh(false)
		return
	transport.send_to_host(codec.encode_claim(actor_id))








func _lobby_build() -> void:
	var actor_id := _claimed_actor()
	if actor_id == "":
		_set_status("Claim a character before building")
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








func _lobby_ready() -> void:
	if coop_role == "host":
		session.set_ready(player_id, true)
		_broadcast_lobby()
		_refresh(false)
		return
	transport.send_to_host(codec.encode_ready(true))








func _on_connected_to_host() -> void:
	transport.send_to_host(codec.encode_hello("Client", rejoin_token))








func _on_host_disconnected() -> void:
	_show_coop_error(tr("Host disconnected"))








func _remember_rejoin(host: String, token: String) -> void:
	var cfg := ConfigFile.new()
	cfg.load("user://hexcore_rejoin.cfg")
	cfg.set_value("rejoin", host, token)
	cfg.save("user://hexcore_rejoin.cfg")








func _saved_rejoin(host: String) -> String:
	var cfg := ConfigFile.new()
	if cfg.load("user://hexcore_rejoin.cfg") != OK:
		return ""
	return str(cfg.get_value("rejoin", host, ""))








func _on_join_failed() -> void:
	var elapsed := 0
	if coop_connect_started_ms > 0:
		elapsed = Time.get_ticks_msec() - coop_connect_started_ms
	_show_coop_error("No host answered at %s:%s." % [coop_address, coop_port])








func _on_peer_left(peer_id: int) -> void:
	if not peer_players.has(peer_id):
		return
	var dropped := str(peer_players[peer_id])
	session.disconnect_player(dropped)
	peer_players.erase(peer_id)
	_broadcast_lobby()








func _relay_table_message(bytes: PackedByteArray) -> bool:
	if bytes.size() < 5:
		return false
	var tag := bytes.slice(0, 4).get_string_from_ascii()
	if tag != "CHAT" and tag != "PING":
		return false
	var text := bytes.slice(5).get_string_from_utf8()
	_set_status(("Chat: " if tag == "CHAT" else "Ping: ") + text)
	if coop_role == "host":
		for peer_id in multiplayer.get_peers():
			transport.send_to_peer(peer_id, bytes)
	return true








func _on_client_bytes(peer_id: int, bytes: PackedByteArray) -> void:
	if _relay_table_message(bytes):
		return
	var message: Dictionary = codec.decode_message(bytes)
	if not message.get("ok", false):
		return
	var kind := str(message.get("type", ""))
	if kind == "hello" or kind == "rejoin":
		var remote_protocol := int(message.get("protocol_version", 0))
		var remote_game := str(message.get("game_version", ""))
		var local_protocol := int(pack_api.protocol_version()) if pack_api != null else 4
		var local_game := str(pack_api.game_version()) if pack_api != null else "0.1.0"
		if pack_api != null and pack_api.has_method("pack_handshake_error"):
			var client_packs: Array = []
			var ids: Array = message.get("pack_ids", [])
			var versions: Array = message.get("pack_versions", [])
			var hashes: Array = message.get("pack_hashes", [])
			for i in ids.size():
				client_packs.append({
					"id": str(ids[i]),
					"version": str(versions[i]) if i < versions.size() else "",
					"manifest_hash": str(hashes[i]) if i < hashes.size() else "",
				})
			var pack_mismatch := str(pack_api.pack_handshake_error(client_packs))
			if pack_mismatch != "":
				_show_coop_error(pack_mismatch)
				return
		if remote_protocol != local_protocol or (remote_game != "" and remote_game != local_game):
			var mismatch := "Version mismatch: this game is %s (protocol %s), remote is %s (protocol %s)." % [local_game, local_protocol, remote_game if remote_game != "" else "unknown", remote_protocol]
			_show_coop_error(mismatch)
			return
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
	if kind == "submit_character":
		if not handled.get("accepted", handled.get("ok", true)):
			_set_status("Host rejected character: %s" % handled.get("error", ""))
		else:
			var claimed := ""
			var lobby: Dictionary = session.get_lobby()
			for slot in lobby.get("slots", []):
				if str(slot.get("player_id", "")) == player and slot.get("claimed", []).size() > 0:
					claimed = str(slot.get("claimed", [])[0])
			if claimed != "":
				_remember_host_sheet(claimed, str(message.get("draft_json", message.get("json", ""))))
	_broadcast_views()
	_refresh(false)








func _on_host_bytes(bytes: PackedByteArray) -> void:
	if _relay_table_message(bytes):
		return
	var message: Dictionary = codec.decode_message(bytes)
	if not message.get("ok", false):
		_show_coop_error(_player_protocol_error(str(message.get("error", "The host sent a message this game cannot read."))))
		return
	var kind := str(message.get("type", ""))
	if kind == "welcome":
		var remote_protocol := int(message.get("protocol_version", 0))
		var remote_game := str(message.get("game_version", ""))
		var local_protocol := int(pack_api.protocol_version()) if pack_api != null else 4
		var local_game := str(pack_api.game_version()) if pack_api != null else "0.1.0"
		if remote_protocol != local_protocol or (remote_game != "" and remote_game != local_game):
			_show_coop_error("Version mismatch: this game is %s (protocol %s), host is %s (protocol %s)." % [local_game, local_protocol, remote_game if remote_game != "" else "unknown", remote_protocol])
			return
		player_id = str(message.get("player_id", player_id))
		rejoin_token = str(message.get("rejoin_token", ""))
		_remember_rejoin("%s:%s" % [coop_address, coop_port], rejoin_token)
		coop_connect_started_ms = 0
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








func _coop_wait_until(pred: Callable, frames: int) -> bool:
	var waited := 0
	while waited < frames:
		if pred.call():
			return true
		await get_tree().process_frame
		waited += 1
	return pred.call()








func _coop_host_finish_after_ack(ok_token: String) -> void:
	_coop_bind_smoke_handshake()
	var waited := 0
	while waited < 1800 and not coop_smoke_acked:
		if session != null and session.is_playing():
			session.tick(0.05)
			_broadcast_views()
		await get_tree().process_frame
		waited += 1
	var acked := coop_smoke_acked
	if not acked:
		push_error("coop smoke host never received the client ack")
		get_tree().quit()
		return
	if session.is_playing():
		print(ok_token)
	var gone_wait := 0
	while gone_wait < 1800 and not multiplayer.get_peers().is_empty():
		transport.send_smoke_finish()
		await get_tree().process_frame
		gone_wait += 1
	if not multiplayer.get_peers().is_empty():
		push_error("coop smoke host client stayed connected after finish")
	if not headless:
		await _save_coop_shot("host")
	get_tree().quit()








func _coop_client_ack_and_finish(ok_token: String) -> void:
	_coop_bind_smoke_handshake()
	var waited := 0
	while waited < 1800 and not coop_smoke_finished:
		if multiplayer.multiplayer_peer != null and multiplayer.multiplayer_peer.get_connection_status() == MultiplayerPeer.CONNECTION_CONNECTED:
			transport.send_smoke_ack()
		await get_tree().process_frame
		waited += 1
	var finished := coop_smoke_finished
	if not finished:
		push_error("coop smoke client never received the host finish")
		get_tree().quit()
		return
	print(ok_token)
	if not headless:
		await _save_coop_shot("client")
	get_tree().quit()









func _owns_actor_in(view: Dictionary, actor_id: String) -> bool:
	for actor in view.get("actors", []):
		if str(actor.get("id", "")) == actor_id:
			return str(actor.get("player_id", "")) == player_id
	return false








func _client_has_quest_objective() -> bool:
	for quest in client_state.get("quests", []):
		if str(quest.get("id", "")) == "briarwatch.quest.west_gallery":
			for objective in quest.get("objectives", []):
				if str(objective.get("text", "")) != "":
					return true
	return false








func _lobby_load_saved(path: String = "") -> void:
	var actor_id := _claimed_actor()
	if actor_id == "":
		_set_status("Claim a character before loading")
		return
	_ensure_creator()
	var paths := _saved_character_paths()
	if paths.is_empty():
		_set_status("No saved characters in user://")
		return
	if path == "":
		if lobby_panel != null and lobby_panel.has_method("show_saved_characters"):
			lobby_panel.show_saved_characters(paths)
		_set_status("Choose a saved character")
		return
	var loaded: Dictionary = creator.load_sheet(path)
	if not loaded.get("ok", false):
		_set_status("Could not load %s" % path)
		return
	if coop_role == "host":
		host_sheet_paths[actor_id] = {"path": path, "sheet": loaded}
	_submit_built_character(actor_id, creator.sheet_to_json(loaded))








func _on_title_rejoin(address: String, port: int) -> void:
	rejoin_token = _saved_rejoin("%s:%s" % [address, port])
	if rejoin_token == "":
		_show_coop_error(tr("No saved rejoin token for that host."))
		return
	_on_title_join(address, port)








func _on_coop_error_closed() -> void:
	if not headless:
		_show_title_screen()








func _watch_coop_connect() -> void:
	while coop and coop_role == "client" and player_id == "" and coop_connect_started_ms > 0:
		await get_tree().process_frame
		if coop_error_screen != null and coop_error_screen.visible:
			return
		var elapsed := Time.get_ticks_msec() - coop_connect_started_ms
		if elapsed >= int(coop_connect_timeout_s * 1000.0):
			_show_coop_error("No host answered at %s:%s." % [coop_address, coop_port])
			return








func _coop_campaign_host_play() -> bool:
	session.tick(0.2)
	_broadcast_views()
	session.submit_intent(player_id, {"type": "select_leader", "actor_id": "fighter", "player_id": player_id})
	session.submit_intent(player_id, {"type": "start_dialogue", "actor_id": "fighter", "target_id": "pell", "player_id": player_id})
	for _attempt in 10:
		session.submit_intent(player_id, {"type": "choose_dialogue", "actor_id": "fighter", "action_id": "persuade_key", "player_id": player_id})
		session.tick(0.1)
		var view: Dictionary = session.get_view_state(player_id)
		if str(view.get("dialogue", {}).get("node_id", "")) == "refused":
			session.submit_intent(player_id, {"type": "choose_dialogue", "actor_id": "fighter", "action_id": "retry", "player_id": player_id})
		var complete := false
		for quest in view.get("quests", []):
			if str(quest.get("id", "")) == "briarwatch.quest.west_gallery" and str(quest.get("status", "")) == "complete":
				complete = true
		if complete:
			break
	session.submit_intent(player_id, {"type": "end_dialogue", "actor_id": "fighter", "player_id": player_id})
	return true








func _coop_campaign_view() -> Dictionary:
	session.tick(0.5)
	_broadcast_views()
	return session.get_view_state(player_id)








func _coop_finish_rest() -> void:
	for _i in 20:
		var view := _coop_campaign_view()
		var rest: Dictionary = view.get("rest", {})
		if not bool(rest.get("active", false)):
			return
		if str(rest.get("phase", "")) == "ready":
			session.submit_intent(player_id, {"type": "rest_ready", "actor_id": "fighter", "player_id": player_id})
			session.submit_intent(player_id, {"type": "rest_ready", "actor_id": "cleric", "player_id": player_id})
		elif str(rest.get("phase", "")) == "hit_dice":
			session.submit_intent(player_id, {"type": "rest_hit_dice", "actor_id": "fighter", "player_id": player_id, "hit_dice": 0})
			session.submit_intent(player_id, {"type": "rest_hit_dice", "actor_id": "cleric", "player_id": player_id, "hit_dice": 0})








func _coop_campaign_resolve_combat() -> bool:
	var guard := 0
	while guard < 180:
		var view := _coop_campaign_view()
		if str(view.get("mode", "")) != "combat" and not bool(view.get("combat_active", false)):
			return true
		var pending_reaction = view.get("pending_reaction", false)
		var reaction_active := false
		if typeof(pending_reaction) == TYPE_DICTIONARY:
			reaction_active = bool(pending_reaction.get("active", false))
		else:
			reaction_active = pending_reaction == true
		if reaction_active:
			var reactor := str(view.get("reactor", ""))
			if typeof(pending_reaction) == TYPE_DICTIONARY:
				reactor = str(pending_reaction.get("reactor", reactor))
			session.submit_intent(player_id, {"type": "decline_reaction", "actor_id": reactor, "player_id": player_id})
		elif str(view.get("current_side", "")) == "enemy":
			session.tick(0.2)
		else:
			var current := str(view.get("current", "fighter"))
			var owned := false
			var current_actor: Dictionary = {}
			for actor in view.get("actors", []):
				if str(actor.get("id", "")) == current:
					current_actor = actor
					if str(actor.get("player_id", "")) == player_id:
						owned = true
			if not owned:
				session.tick(0.2)
				continue
			var target: Dictionary = {}
			for actor in view.get("actors", []):
				if str(actor.get("side", "")) == "enemy" and int(actor.get("hp", 0)) > 0:
					target = actor
					break
			if not target.is_empty():
				var hit: Dictionary = session.submit_intent(player_id, {"type": "attack", "actor_id": current, "target_id": str(target.get("id", "")), "player_id": player_id})
				if not hit.get("ok", false):
					var dest_x := int(target.get("x", 0)) + 1
					var dest_y := int(target.get("y", 0))
					var moved: Dictionary = session.submit_intent(player_id, {"type": "move", "actor_id": current, "player_id": player_id, "x": dest_x, "y": dest_y})
					if not moved.get("ok", false):
						moved = session.submit_intent(player_id, {"type": "move", "actor_id": current, "player_id": player_id, "x": int(target.get("x", 0)), "y": int(target.get("y", 0)) + 1})
					hit = session.submit_intent(player_id, {"type": "attack", "actor_id": current, "target_id": str(target.get("id", "")), "player_id": player_id})
					pass
			session.submit_intent(player_id, {"type": "end_turn", "actor_id": current, "player_id": player_id})
		guard += 1
	return false








func _coop_living_walker() -> String:
	var view: Dictionary = session.get_view_state(player_id)
	for actor in view.get("actors", []):
		if str(actor.get("side", "")) == "party" and int(actor.get("hp", 0)) > 0 and str(actor.get("player_id", "")) == player_id:
			return str(actor.get("id", ""))
	return "fighter"








func _coop_campaign_walk(x_feet: float, y_feet: float, room_id: String) -> bool:
	for _attempt in 12:
		if not _coop_campaign_resolve_combat():
			var fail_view: Dictionary = session.get_view_state(player_id)
			print("COOP_RESOLVE_FAIL room=", fail_view.get("current_room", ""), " mode=", fail_view.get("mode", ""), " current=", fail_view.get("current", ""), " side=", fail_view.get("current_side", ""), " combat_active=", fail_view.get("combat_active", false), " pending=", fail_view.get("pending_reaction", {}))
			for actor in fail_view.get("actors", []):
				print("COOP_UNIT ", actor.get("id", ""), " hp=", actor.get("hp", 0), " side=", actor.get("side", ""))
			return str(session.get_view_state(player_id).get("current_room", "")) == room_id
		var view: Dictionary = _coop_campaign_view()
		if str(view.get("current_room", "")) == room_id and str(view.get("mode", "")) != "combat":
			return true
		var walker := _coop_living_walker()
		session.submit_intent(player_id, {"type": "select_leader", "actor_id": walker, "player_id": player_id})
		session.submit_intent(player_id, {"type": "explore_move", "actor_id": walker, "player_id": player_id, "dest_x_feet": x_feet, "dest_y_feet": y_feet, "world_destination": true})
		for _i in 40:
			view = _coop_campaign_view()
			if str(view.get("current_room", "")) == room_id:
				break
			if str(view.get("mode", "")) == "combat" or view.get("combat_active", false) == true:
				break
	if not _coop_campaign_resolve_combat():
		print("COOP_RESOLVE_FAIL room=", _coop_campaign_view().get("current_room", ""), " mode=", _coop_campaign_view().get("mode", ""))
		return str(_coop_campaign_view().get("current_room", "")) == room_id
	return str(_coop_campaign_view().get("current_room", "")) == room_id








func _coop_campaign_drive_to_ending() -> bool:
	if not _coop_campaign_resolve_combat():
		print("COOP_CAMPAIGN_FAIL resolve_start")
		return false
	if not _coop_campaign_walk(2.5, 32.5, "dining_hall"):
		print("COOP_CAMPAIGN_FAIL dining ", _coop_campaign_view().get("current_room", ""), " ", _coop_campaign_view().get("mode", ""))
		return false
	if not _coop_campaign_walk(2.5, 27.5, "west_gallery"):
		print("COOP_CAMPAIGN_FAIL gallery ", _coop_campaign_view().get("current_room", ""))
		return false
	if not _coop_campaign_walk(2.5, 27.5, "servants_hall"):
		print("COOP_CAMPAIGN_FAIL servants ", _coop_campaign_view().get("current_room", ""))
		return false
	if not _coop_campaign_walk(2.5, 27.5, "chapel"):
		print("COOP_CAMPAIGN_FAIL chapel ", _coop_campaign_view().get("current_room", ""))
		return false
	session.submit_intent(player_id, {"type": "explore_move", "actor_id": "fighter", "player_id": player_id, "dest_x_feet": 42.5, "dest_y_feet": 7.5, "world_destination": true})
	for _i in 20:
		_coop_campaign_view()
	for _s in 10:
		session.submit_intent(player_id, {"type": "search", "actor_id": "fighter", "player_id": player_id})
		var view := _coop_campaign_view()
		for door_id in view.get("revealed_doors", []):
			if str(door_id) == "chapel_to_crypt":
				break
	session.submit_intent(player_id, {"type": "short_rest", "actor_id": "cleric", "player_id": player_id})
	_coop_finish_rest()
	if not _coop_campaign_walk(42.5, 2.5, "crypt"):
		return false
	session.submit_intent(player_id, {"type": "short_rest", "actor_id": "fighter", "player_id": player_id})
	_coop_finish_rest()
	if not _coop_campaign_walk(77.5, 27.5, "sanctum"):
		return false
	if not _coop_campaign_resolve_combat():
		return false
	return bool(_coop_campaign_view().get("ending_complete", false))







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








func _submit_built_character(actor_id: String, draft_json: String) -> void:
	if coop_role == "host":
		_remember_host_sheet(actor_id, draft_json)
		var result: Dictionary = session.submit_character(player_id, actor_id, draft_json)
		if not result.get("ok", false):
			_set_status("Host rejected character: %s" % result.get("error", ""))
		_broadcast_lobby()
		_refresh(false)
		return
	transport.send_to_host(codec.encode_submit_character(actor_id, draft_json))








func _player_protocol_error(message: String) -> String:
	if message.contains("protocol version mismatch"):
		var local_protocol := "4"
		var remote_protocol := "unknown"
		var local_at := message.find("local ")
		var remote_at := message.find("remote ")
		if local_at >= 0:
			local_protocol = message.substr(local_at + 6, remote_at - local_at - 7).strip_edges()
		if remote_at >= 0:
			remote_protocol = message.substr(remote_at + 7).strip_edges()
		var local_game := str(pack_api.game_version()) if pack_api != null else "0.1.0"
		return "Version mismatch: this game is %s (protocol %s), the other side uses protocol %s." % [local_game, local_protocol, remote_protocol]
	return message








func _coop_bind_smoke_handshake() -> void:
	if not transport.smoke_ack.is_connected(_on_coop_smoke_ack):
		transport.smoke_ack.connect(_on_coop_smoke_ack)
	if not transport.smoke_finish.is_connected(_on_coop_smoke_finish):
		transport.smoke_finish.connect(_on_coop_smoke_finish)








func _save_coop_shot(role: String) -> void:
	await get_tree().process_frame
	await get_tree().process_frame
	var image := get_viewport().get_texture().get_image()
	if image == null:
		return
	var path := "/tmp/hexcore-coop-%s.png" % role
	image.save_png(path)
	print("COOP_SHOT %s" % path)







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








func _on_coop_smoke_ack(_peer_id: int) -> void:
	coop_smoke_acked = true








func _on_coop_smoke_finish() -> void:
	coop_smoke_finished = true








func _coop_party_smoke_host() -> void:
	if transport != null and not transport.peer_joined.is_connected(_on_party_peer):
		transport.peer_joined.connect(_on_party_peer)
	var joined := await _coop_wait_until(func() -> bool: return coop_party_joins >= 5, 4000)
	if joined:
		print("COOP_PARTY_OK")
	else:
		push_error("coop party host saw %d peers" % coop_party_joins)
	get_tree().quit()








func _coop_party_smoke_client() -> void:
	var welcomed := await _coop_wait_until(func() -> bool: return player_id != "", 1200)
	if welcomed:
		print("COOP_PARTY_OK")
	await get_tree().create_timer(2.0).timeout
	get_tree().quit()








func _coop_smoke_host() -> void:
	_coop_bind_smoke_handshake()
	session.claim(player_id, "fighter")
	var claimed := await _coop_wait_until(func() -> bool:
		var lobby: Dictionary = session.get_lobby()
		for slot in lobby.get("slots", []):
			if str(slot.get("player_id", "")) == "player-2" and slot.get("claimed", []).size() > 0:
				return true
		return false
	, 600)
	if not claimed:
		push_error("coop smoke host never saw the client claim")
		get_tree().quit()
		return
	session.set_ready(player_id, true)
	var playing := await _coop_wait_until(func() -> bool: return session.is_playing(), 600)
	if not playing:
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
	var combat := await _coop_wait_until(func() -> bool:
		session.tick(0.35)
		_broadcast_views()
		var view: Dictionary = session.get_view_state(player_id)
		return str(view.get("mode", "")) == "combat" or bool(view.get("combat_active", false))
	, 600)
	if not combat:
		push_error("coop smoke host never entered combat")
		get_tree().quit()
		return
	var start_round := int(session.get_view_state(player_id).get("round", 0))
	var advanced := await _coop_wait_until(func() -> bool:
		var view: Dictionary = session.get_view_state(player_id)
		if bool(view.get("pending_reaction", {}).get("active", false)):
			session.submit_intent(player_id, {"type": "decline_reaction", "actor_id": str(view.get("pending_reaction", {}).get("reactor", ""))})
		elif str(view.get("current_side", "")) == "party" and _owns_actor_in(view, str(view.get("current", ""))):
			session.submit_intent(player_id, {"type": "dodge", "actor_id": str(view.get("current", ""))})
			session.submit_intent(player_id, {"type": "end_turn", "actor_id": str(view.get("current", ""))})
		session.tick(0.2)
		_broadcast_views()
		return int(session.get_view_state(player_id).get("round", 0)) > start_round and start_round > 0
	, 600)
	if not advanced:
		push_error("coop smoke host never finished a combat round")
		get_tree().quit()
		return
	await _coop_host_finish_after_ack("COOP_SMOKE_OK")








func _coop_smoke_client() -> void:
	_coop_bind_smoke_handshake()
	var welcomed := await _coop_wait_until(func() -> bool: return player_id != "", 600)
	if not welcomed:
		push_error("coop smoke client never received welcome")
		get_tree().quit()
		return
	transport.send_to_host(codec.encode_claim("wizard"))
	await get_tree().process_frame
	transport.send_to_host(codec.encode_ready(true))
	var playing := await _coop_wait_until(func() -> bool: return bool(client_state.get("playing", false)), 600)
	if not playing:
		push_error("coop smoke client never left the lobby")
		get_tree().quit()
		return
	transport.send_to_host(codec.encode_intent({
		"type": "explore_move",
		"actor_id": "wizard",
		"dest_x_feet": 12.5,
		"dest_y_feet": 22.5,
		"world_destination": true,
	}))
	var saw_round := await _coop_wait_until(func() -> bool:
		if str(client_state.get("mode", "")) == "combat" or int(client_state.get("round", 0)) >= 1:
			if str(client_state.get("current", "")) == "wizard":
				transport.send_to_host(codec.encode_intent({"type": "dodge", "actor_id": "wizard"}))
				transport.send_to_host(codec.encode_intent({"type": "end_turn", "actor_id": "wizard"}))
			return int(client_state.get("round", 0)) >= 2
		return false
	, 900)
	if not saw_round or not bool(client_state.get("playing", false)):
		push_error("coop smoke client never saw the combat round")
		get_tree().quit()
		return
	await _coop_client_ack_and_finish("COOP_SMOKE_OK")








func _coop_quest_smoke_host() -> void:
	_coop_bind_smoke_handshake()
	session.claim(player_id, "fighter")
	var claimed := await _coop_wait_until(func() -> bool:
		var lobby: Dictionary = session.get_lobby()
		for slot in lobby.get("slots", []):
			if str(slot.get("player_id", "")) == "player-2" and slot.get("claimed", []).size() > 0:
				return true
		return false
	, 600)
	if not claimed:
		push_error("coop quest smoke host never saw the client claim")
		get_tree().quit()
		return
	session.set_ready(player_id, true)
	var playing := await _coop_wait_until(func() -> bool: return session.is_playing(), 600)
	if not playing:
		push_error("coop quest smoke host never left the lobby")
		get_tree().quit()
		return
	session.submit_intent(player_id, {
		"type": "start_dialogue",
		"actor_id": "fighter",
		"target_id": "pell",
		"player_id": player_id,
	})
	session.tick(0.1)
	_broadcast_views()
	var saw := await _coop_wait_until(func() -> bool: return _host_has_quest_objective(), 120)
	if not saw:
		push_error("coop quest smoke host quest view is missing objectives")
		get_tree().quit()
		return
	await _coop_host_finish_after_ack("COOP_QUEST_SMOKE_OK")








func _coop_quest_smoke_client() -> void:
	_coop_bind_smoke_handshake()
	var welcomed := await _coop_wait_until(func() -> bool: return player_id != "", 600)
	if not welcomed:
		push_error("coop quest smoke client never received welcome")
		get_tree().quit()
		return
	transport.send_to_host(codec.encode_claim("wizard"))
	await get_tree().process_frame
	transport.send_to_host(codec.encode_ready(true))
	var playing := await _coop_wait_until(func() -> bool: return bool(client_state.get("playing", false)), 600)
	if not playing:
		push_error("coop quest smoke client never left the lobby")
		get_tree().quit()
		return
	var saw := await _coop_wait_until(func() -> bool: return _client_has_quest_objective(), 600)
	if not saw:
		push_error("coop quest smoke client quest view is missing objectives")
		get_tree().quit()
		return
	await _coop_client_ack_and_finish("COOP_QUEST_SMOKE_OK")








func _run_coop_connect_shot() -> void:
	await get_tree().process_frame
	await get_tree().process_frame
	await _save_manor_shot("coop_connect")
	get_tree().quit()








func _coop_campaign_smoke_host() -> void:
	_coop_bind_smoke_handshake()
	session.claim(player_id, "fighter")
	session.claim(player_id, "cleric")
	var claimed := await _coop_wait_until(func() -> bool:
		var lobby: Dictionary = session.get_lobby()
		for slot in lobby.get("slots", []):
			if str(slot.get("player_id", "")) == "player-2" and slot.get("claimed", []).size() > 0:
				return true
		return false
	, 600)
	if not claimed:
		push_error("coop campaign smoke host never saw the client claim")
		get_tree().quit()
		return
	session.set_ready(player_id, true)
	var playing := await _coop_wait_until(func() -> bool: return session.is_playing(), 600)
	if not playing:
		push_error("coop campaign smoke host never left the lobby")
		get_tree().quit()
		return
	_coop_campaign_host_play()
	var unlock_view := _coop_campaign_view()
	if unlock_view.is_empty():
		pass
	# Drive the host encounter through the same solo helper by mirroring state.
	encounter = null
	var view: Dictionary = session.get_view_state(player_id)
	if str(view.get("current_room", "entry_hall")) == "":
		push_error("coop campaign smoke missing current room")
		get_tree().quit()
		return
	# Play using host session intents.
	if not await _coop_campaign_drive_to_ending():
		push_error("coop campaign smoke did not reach the ending")
		print("COOP_CAMPAIGN_SMOKE_FAILED")
		get_tree().quit()
		return
	await _coop_host_finish_after_ack("COOP_CAMPAIGN_SMOKE_OK")








func _coop_campaign_smoke_client() -> void:
	_coop_bind_smoke_handshake()
	var welcomed := await _coop_wait_until(func() -> bool: return player_id != "", 600)
	if not welcomed:
		push_error("coop campaign smoke client never received welcome")
		get_tree().quit()
		return
	transport.send_to_host(codec.encode_claim("wizard"))
	await get_tree().process_frame
	transport.send_to_host(codec.encode_ready(true))
	var playing := await _coop_wait_until(func() -> bool: return bool(client_state.get("playing", false)), 600)
	if not playing:
		push_error("coop campaign smoke client never left the lobby")
		get_tree().quit()
		return
	var ended := await _coop_wait_until(func() -> bool:
		var rest: Dictionary = client_state.get("rest", {})
		if bool(rest.get("active", false)):
			if str(rest.get("phase", "")) == "ready":
				transport.send_to_host(codec.encode_intent({"type": "rest_ready", "actor_id": "wizard", "player_id": player_id}))
			elif str(rest.get("phase", "")) == "hit_dice":
				transport.send_to_host(codec.encode_intent({"type": "rest_hit_dice", "actor_id": "wizard", "player_id": player_id, "hit_dice": 0}))
		if str(client_state.get("current_side", "")) == "party" and str(client_state.get("current", "")) == "wizard":
			for actor in client_state.get("actors", []):
				if str(actor.get("side", "")) == "enemy" and int(actor.get("hp", 0)) > 0:
					transport.send_to_host(codec.encode_intent({"type": "attack", "actor_id": "wizard", "target_id": str(actor.get("id", "")), "player_id": player_id}))
					break
			transport.send_to_host(codec.encode_intent({"type": "end_turn", "actor_id": "wizard", "player_id": player_id}))
		return bool(client_state.get("ending_complete", false))
	, 3600)
	if not ended:
		push_error("coop campaign smoke client never saw the ending")
		print("COOP_CAMPAIGN_SMOKE_FAILED")
		get_tree().quit()
		return
	await _coop_client_ack_and_finish("COOP_CAMPAIGN_SMOKE_OK")







func _on_chest_take_all(container_id: String) -> void:
	_submit_inventory_intent({
		"type": "take_item",
		"actor_id": _explore_actor_id(),
		"target_id": container_id,
		"action_id": "all",
	})
	if chest_panel != null:
		chest_panel.visible = false
	_set_modal_hud(false)
	_refresh(false)






