extends "res://main_smoke.gd"

func _ready() -> void:
	OS.set_environment("HEXCORE_ASSET_ROOT", ProjectSettings.globalize_path("res://"))
	process_mode = Node.PROCESS_MODE_ALWAYS
	boot_started_ms = Time.get_ticks_msec()
	headless = DisplayServer.get_name() == "headless"
	DisplayServer.window_set_title(str(ProjectSettings.get_setting("application/config/name", "Hexcore Sample")))
	loading_screen = get_node_or_null("LoadingLayer/LoadingScreen")
	_show_loading("Lighting the hall...", 0.06)
	_parse_coop_args()
	_parse_party_args()
	call_deferred("_boot")








func _modded_detail() -> String:
	if pack_api == null:
		return ""
	var mount: Dictionary = pack_api.get_mount()
	if not bool(mount.get("modded", false)):
		return ""
	var packs: Array = mount.get("packs", [])
	var names: PackedStringArray = []
	for pack in packs:
		names.append(str(pack.get("id", pack.get("path", "pack"))))
	if names.is_empty():
		names.append(str(mount.get("pack_id", "unsigned pack")))
	return "Modded because these packs are unsigned or changed: " + ", ".join(names)








func _process(delta: float) -> void:
	if get_tree().paused:
		return
	var profiling := OS.get_cmdline_user_args().has("--frame-profile")
	var wall_now := Time.get_ticks_usec()
	if profiling and _profile_last_wall_us > 0:
		_profile_add("wall", _profile_last_wall_us)
	_profile_last_wall_us = wall_now
	var t0 := Time.get_ticks_usec()
	if graphics != null and graphics.has_method("tick"):
		var party_origin := Vector3.ZERO
		if not state.is_empty():
			party_origin = _actor_world_pos(_actor_in(state, str(state.get("leader", "fighter"))))
		var look_at := party_origin
		if camera_rig != null:
			look_at = camera_rig.global_position
		graphics.tick(_active_camera(), party_origin, look_at)
	if profiling:
		_profile_add("graphics.tick", t0)
	if coop:
		_coop_process(delta)
		if headless:
			return
		_update_floaters(delta)
		if not state.is_empty() and not busy:
			_update_hover()
			_separate_nameplates()
		_fade_occluders()
		return
	var benching := OS.get_cmdline_user_args().has("--frame-bench")
	if headless and not profiling and not benching:
		return
	var bench_started := Time.get_ticks_usec()
	t0 = Time.get_ticks_usec()
	_update_floaters(delta)
	if profiling:
		_profile_add("floaters", t0)
	if state.is_empty() or busy:
		_fade_occluders()
		return
	if status_hold != "" and Time.get_ticks_msec() >= status_hold_until_ms:
		_clear_status_hold()
		_rebuild_hud()
	if shot_hold:
		_fade_occluders()
		return
	if str(state.get("mode", "")) == "exploration" or _has_roamer():
		t0 = Time.get_ticks_usec()
		encounter.advance_exploration(delta)
		if profiling:
			_profile_add("advance_exploration", t0)
		t0 = Time.get_ticks_usec()
		_play_gameplay_sfx()
		if profiling:
			_profile_add("gameplay_sfx", t0)
		t0 = Time.get_ticks_usec()
		_refresh_exploration_frame()
		_sync_camera_bounds()
		_follow_active()
		if profiling:
			_profile_add("refresh_exploration", t0)
	else:
		t0 = Time.get_ticks_usec()
		_refresh(false)
		if profiling:
			_profile_add("refresh", t0)
	t0 = Time.get_ticks_usec()
	_update_hover()
	if profiling:
		_profile_add("hover", t0)
	t0 = Time.get_ticks_usec()
	if Time.get_ticks_msec() - _nameplate_ms >= 100:
		_nameplate_ms = Time.get_ticks_msec()
		_separate_nameplates()
	if profiling:
		_profile_add("nameplates", t0)
	t0 = Time.get_ticks_usec()
	_fade_occluders()
	if profiling:
		_profile_add("fade_occluders", t0)
		_profile_frames += 1
		if _profile_frames >= 30:
			var parts: PackedStringArray = PackedStringArray()
			for key in _profile_sums.keys():
				parts.append("%s=%.2f" % [key, float(_profile_sums[key]) / float(_profile_frames)])
			print("HEXCORE_FRAME_PROFILE room=%s frames=%d %s process_ms=%.2f fps=%.2f" % [
				str(state.get("current_room", "")),
				_profile_frames,
				" ".join(parts),
				float(Performance.get_monitor(Performance.TIME_PROCESS)) * 1000.0,
				float(Performance.get_monitor(Performance.TIME_FPS)),
			])
			get_tree().quit()
	if benching and not state.is_empty():
		_bench_cpu_ms += float(Time.get_ticks_usec() - bench_started) / 1000.0
		_bench_frames += 1
		if _bench_frames >= 120:
			var avg := _bench_cpu_ms / float(_bench_frames)
			print("HEXCORE_FRAME_BENCH room=%s frames=%d avg_ms=%.3f" % [str(state.get("current_room", "")), _bench_frames, avg])
			if avg > 8.0:
				print("HEXCORE_FRAME_BENCH_FAILED")
				get_tree().quit(1)
			else:
				print("HEXCORE_FRAME_BENCH_OK")
				get_tree().quit()








func _unhandled_input(event: InputEvent) -> void:
	if event is InputEventKey and event.pressed and event.keycode == KEY_ESCAPE:
		if _info_panel != null and is_instance_valid(_info_panel):
			_toggle_info_panel("sheet")
			return
		_toggle_pause_menu()
		return
	if event is InputEventKey and event.pressed and event.keycode == KEY_F1:
		_toggle_info_panel("controls")
		return
	if event is InputEventKey and event.pressed and event.keycode == KEY_C and not event.ctrl_pressed:
		_toggle_info_panel("sheet")
		return
	if event is InputEventKey and event.pressed and event.keycode == KEY_M:
		_set_status(_modded_detail() if _content_modded() else "Content is official and signed.")
		return
	if event is InputEventKey and event.pressed and event.keycode == KEY_F3:
		if graphics != null and graphics.has_method("toggle_overlay"):
			graphics.toggle_overlay()
		return
	if event is InputEventKey and event.pressed and event.keycode == KEY_HOME:
		_recenter_camera_on_selected()
		return
	if event is InputEventKey and event.pressed and not event.echo:
		if event.keycode == KEY_TAB:
			_toggle_party_panel()
			return
		if event.keycode == KEY_I:
			_open_inventory()
			return
		if event.keycode == KEY_J:
			_open_quest_log()
			return
		if event.keycode == KEY_R:
			_toggle_party_panel("roster")
			return
	if event is InputEventKey and event.pressed and event.keycode == KEY_ENTER and coop:
		_send_table_message("CHAT", "Ready")
		return
	if event is InputEventKey and event.pressed and event.keycode == KEY_P and coop:
		_send_table_message("PING", "%d,%d" % [hover_cell.x, hover_cell.y])
		return
	if event is InputEventKey and event.pressed and event.keycode == KEY_F8:
		if volume_panel != null:
			volume_panel.visible = not volume_panel.visible
		return
	if headless or busy or state.is_empty() or state.get("finished", false):
		return
	if camera_rig != null and bool(camera_rig.get("entry_panning")):
		if event is InputEventMouseButton and event.pressed:
			if camera_rig.has_method("skip_entry_pan"):
				camera_rig.skip_entry_pan()
			return
		if event is InputEventKey and event.pressed:
			if camera_rig.has_method("skip_entry_pan"):
				camera_rig.skip_entry_pan()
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
		if hover_cell != Vector2i(-1, -1) and has_method("_refresh_nameplate_visibility"):
			hover_cell = Vector2i(-1, -1)
			_refresh_nameplate_visibility()
		hover_cell = Vector2i(-1, -1)
		hover_label.visible = false
		_update_overlays()
		return
	var next_hover: Vector2i = hit.get("cell", Vector2i(-1, -1))
	if next_hover != hover_cell and has_method("_refresh_nameplate_visibility"):
		hover_cell = next_hover
		_refresh_nameplate_visibility()
	hover_cell = next_hover
	var key := "%s:%s:%s:%s" % [mode, selected_attack, selected_spell, hover_cell]
	if key != last_overlay_key:
		last_overlay_key = key
		_update_overlays()
	_update_hover_label(hit)








func _handle_explore_click() -> void:
	var hit := _raycast()
	if hit.is_empty():
		return
	var cell: Vector2i = hit.get("cell", Vector2i(-1, -1))
	var closed_door := _closed_area_door_at(cell)
	if closed_door.is_empty():
		closed_door = _closed_campaign_door_at(cell)
	if not closed_door.is_empty():
		_show_door_prompt(closed_door)
		return
	var open_door := _open_area_door_at(cell)
	if not open_door.is_empty():
		_close_area_door(open_door)
		return
	var container := _container_at(cell)
	if not container.is_empty():
		_open_container(container)
		return
	var drop := _drop_at(cell)
	if not drop.is_empty():
		_submit_inventory_intent({"type": "pickup_drop", "actor_id": _explore_actor_id(), "target_id": str(drop.get("id", ""))})
		_refresh(false)
		return
	var actor_id := str(hit.get("actor_id", ""))
	if actor_id != "":
		var actor := _actor_in(state, actor_id)
		if str(actor.get("side", "")) == "party":
			_submit_select_leader(actor_id)
			_refresh(false)
			return
		if str(actor.get("side", "")) == "npc" and bool(actor.get("visible", false)):
			if bool(actor.get("ambient", false)) and str(actor.get("dialogue", "")) == "":
				return
			_start_dialogue(actor_id)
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
		_set_error_status(str(result.get("error", "failed")))
		return
	_clear_status_hold()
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
		_set_error_status(str(result.get("error", "failed")))
		return
	_clear_status_hold()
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
		_set_status("%s%s" % [str(target.get("name", actor_id)), cover_text])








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








func _fade_occluders() -> void:
	if not bool(str(camera_fade.get("fade_occluders", "true")) == "true"):
		return
	var camera := _active_camera()
	if camera == null:
		return
	if not _fade_yaml_cached:
		_fade_yaml_cached = true
	var yaml := load("res://ui/yaml_config.gd")
	var fade_alpha := float(yaml.as_float(camera_fade, "fade_alpha", 0.16, 0.0, 1.0))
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








func _container_at(cell: Vector2i) -> Dictionary:
	for container in state.get("containers", []):
		if int(container.get("x", -1)) == cell.x and int(container.get("y", -1)) == cell.y:
			return container
	return {}








func _drop_at(cell: Vector2i) -> Dictionary:
	for drop in state.get("drops", []):
		if int(drop.get("x", -1)) == cell.x and int(drop.get("y", -1)) == cell.y:
			return drop
	return {}








func _open_container(container: Dictionary) -> void:
	if str(state.get("mode", "")) == "combat":
		_set_error_status("Chests can only be opened outside initiative.")
		return
	var result := _submit_inventory_intent({
		"type": "open_container",
		"actor_id": _explore_actor_id(),
		"target_id": str(container.get("id", "")),
	})
	if not result.get("ok", false):
		_set_error_status(str(result.get("error", "failed")))
		return
	_refresh(false)
	var opened := {}
	for entry in state.get("containers", []):
		if str(entry.get("id", "")) == str(container.get("id", "")):
			opened = entry
			break
	if chest_panel != null and chest_panel.has_method("show_container"):
		chest_panel.show_container(opened)
		_set_modal_hud(true)








func _closed_area_door_at(cell: Vector2i) -> Dictionary:
	for door in state.get("area_doors", []):
		if not bool(door.get("closed", false)):
			continue
		for door_cell in door.get("cells", []):
			if door_cell is Vector2i and door_cell.x == cell.x and door_cell.y == cell.y:
				return door
			if typeof(door_cell) == TYPE_VECTOR2I and door_cell.x == cell.x and door_cell.y == cell.y:
				return door
			if door_cell is Array and door_cell.size() >= 2 and int(door_cell[0]) == cell.x and int(door_cell[1]) == cell.y:
				return door
	return {}








func _open_area_door_at(cell: Vector2i) -> Dictionary:
	for door in state.get("area_doors", []):
		if bool(door.get("closed", false)):
			continue
		for door_cell in door.get("cells", []):
			if door_cell is Vector2i and door_cell.x == cell.x and door_cell.y == cell.y:
				return door
			if typeof(door_cell) == TYPE_VECTOR2I and door_cell.x == cell.x and door_cell.y == cell.y:
				return door
			if door_cell is Array and door_cell.size() >= 2 and int(door_cell[0]) == cell.x and int(door_cell[1]) == cell.y:
				return door
	return {}








func _close_area_door(door: Dictionary) -> void:
	var result := _submit_inventory_intent({
		"type": "close_door",
		"actor_id": _explore_actor_id(),
		"action_id": str(door.get("id", "")),
		"player_id": player_id,
	})
	if not result.get("ok", false):
		_set_error_status(str(result.get("error", "failed")))
		return
	_refresh(false)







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
	pillar.material_override = _mat(_pal("pillar"), 0.8)
	root.add_child(pillar)
	return root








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
		shot.material_override = _mat(_pal("vfx_missile") if missile else _pal("vfx_bolt"), 0.3)
		shot.position = start
		vfx_root.add_child(shot)
		var tween := create_tween()
		tween.tween_property(shot, "position", finish + Vector3(0.1 * i, 0.05 * i, 0.0), 0.28)
		tween.tween_callback(shot.queue_free)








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
	mat.color = _pal("vfx_cone")
	particles.process_material = mat
	var draw := SphereMesh.new()
	draw.radius = 0.08
	draw.height = 0.16
	particles.draw_pass_1 = draw
	vfx_root.add_child(particles)
	get_tree().create_timer(0.8).timeout.connect(particles.queue_free)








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








func _tint_portrait_model(node: Node, tint: Color) -> void:
	if node is MeshInstance3D:
		var mesh := node as MeshInstance3D
		var mat := StandardMaterial3D.new()
		mat.albedo_color = tint
		mesh.material_override = mat
	for child in node.get_children():
		_tint_portrait_model(child, tint)








func _open_area_door(door: Dictionary) -> void:
	var result := _submit_inventory_intent({
		"type": "open_door",
		"actor_id": _explore_actor_id(),
		"action_id": str(door.get("id", "")),
		"player_id": player_id,
	})
	if not result.get("ok", false):
		_set_error_status(str(result.get("error", "failed")))
		return
	_refresh(false)








func _hidden_area_cell(cell: Vector2i) -> bool:
	for hidden in state.get("hidden_area_cells", []):
		if hidden is Vector2i and hidden.x == cell.x and hidden.y == cell.y:
			return true
	return false


