extends "res://main_state.gd"

# Boot, pack loading, saves, title flow, and encounter start.

func _boot() -> void:
	await get_tree().process_frame
	_set_loading("Reading the palette...", 0.16)
	yaml_color = load("res://yaml_color.gd")
	reload_palette()
	await get_tree().process_frame
	if not _title_only_boot():
		_set_loading("Opening the campaign...", 0.38)
		await get_tree().process_frame
		_prepare_campaign_pack()
	else:
		_set_loading("Finding campaigns...", 0.42)
		await get_tree().process_frame
		_discovered_packs()
	if pending_pck_path != "" and not headless and not allow_pack_scripts and mounted_pack.get("lint_error", "") == "":
		_build_world()
		_build_hud()
		_show_pack_code_warning()
		_hide_loading()
		if pck_warning_shot:
			_run_named_shot("pck_warning")
		return
	if not _title_only_boot():
		_load_spell_names()
	if _wants_creation():
		_hide_loading()
		get_tree().change_scene_to_file.call_deferred("res://creation.tscn")
		return
	if OS.get_cmdline_user_args().has("--gallery") or OS.get_cmdline_user_args().has("--gallery-shot"):
		_hide_loading()
		get_tree().change_scene_to_file.call_deferred("res://gallery.tscn")
		return
	_set_loading("Setting the table...", 0.72)
	await get_tree().process_frame
	if not _title_only_boot():
		_build_world()
		_build_hud()
	ending_screen = get_node_or_null("EndingLayer/EndingScreen")
	if ending_screen != null and ending_screen.has_signal("closed"):
		ending_screen.closed.connect(_on_ending_closed)
	if coop:
		_start_coop()
		return
	if party_smoke:
		_run_party_smoke()
		return
	if hud_layout_smoke:
		_run_hud_layout_smoke()
		return
	if manor_smoke:
		await _start_solo_encounter()
		return
	if immersion_smoke or immersion_shot or vision_smoke or entry_hall_shot:
		await _start_solo_encounter()
		return
	if goblin_den_smoke or goblin_den_shot:
		await _start_solo_encounter()
		return
	if goblin_den_guide_shots:
		var den_pack := campaign_pack_path
		_show_title_screen()
		_run_goblin_den_guide_shots(den_pack)
		return
	if manor_rooms_smoke:
		await _start_solo_encounter()
		return
	if continue_save_smoke:
		await _start_solo_encounter()
		return
	if continue_smoke or continue_ending_smoke:
		_continue_from_save()
		return
	if inventory_smoke:
		await _start_solo_encounter()
		return
	if inventory_shot:
		await _start_solo_encounter()
		return
	if gdextension_guard_smoke:
		_run_gdextension_guard_smoke()
		return
	if dialogue_smoke or dialogue_shot or dialogue_threat_shot:
		await _start_solo_encounter()
		return
	if manor_campaign_smoke or manor_campaign_shot:
		await _start_solo_encounter()
		return
	if theme_smoke:
		_run_theme_smoke()
		return
	if theme_shot:
		_show_title_screen()
		_run_theme_shot()
		return
	if polish_shot:
		_run_polish_shot()
		return
	if look_shot:
		_run_look_shot()
		return
	if model_idle_check:
		_run_model_idle_check()
		return
	if picker_smoke or picker_shot or picker_empty_shot or picker_broken_shot:
		_show_title_screen()
		if picker_shot:
			_run_picker_shot()
		elif picker_empty_shot:
			_run_named_shot("picker_empty")
		elif picker_broken_shot:
			_run_named_shot("picker_broken")
		else:
			_run_picker_smoke()
		return
	if broken_pack_shot:
		await _start_solo_encounter()
		_run_broken_pack_shot()
		return
	if pck_warning_shot:
		_show_pack_code_warning()
		_run_named_shot("pck_warning")
		return
	if corrupt_glb_smoke:
		_run_corrupt_glb_smoke()
		return
	if glb_smoke:
		await _start_solo_encounter()
		return
	if coop_connect_smoke or coop_connect_shot:
		coop = true
		coop_role = "client"
		_start_coop()
		return
	if reaction_smoke:
		_run_reaction_smoke()
		return
	if spell_vfx_shot != "":
		_run_spell_vfx_shot()
		return
	if ux_shot != "":
		_run_ux_shot()
		return
	if portrait_shot:
		_run_portrait_shot()
		return
	if batch3_shot != "":
		_run_batch3_shot()
		return
	if batch4_shot != "":
		_run_batch4_shot()
		return
	if theme_shot_kind != "":
		_run_theme_sheet_shot()
		return
	if _wants_continue() or _wants_continue_shot():
		_continue_from_save()
		return
	if _wants_title_shot():
		_show_title_screen()
		_run_title_shot()
		return
	if not headless and not _wants_demo_party() and party_paths.is_empty() and encounter_path == "":
		_show_title_screen()
		return
	if not headless and party_paths.is_empty() and not _wants_demo_party():
		_show_party_select()
		return
	await _start_solo_encounter()
	_hide_loading()
	if not OS.get_cmdline_user_args().has("--mothwick-smoke"):
		print("HEXCORE_BOOT_MS %d" % (Time.get_ticks_msec() - boot_started_ms))








func _title_only_boot() -> bool:
	if headless or coop:
		return false
	for arg in OS.get_cmdline_user_args():
		if str(arg).begins_with("--"):
			return false
	return party_paths.is_empty() and encounter_path == ""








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








func _parse_party_args() -> void:
	var args := OS.get_cmdline_user_args()
	var i := 0
	while i < args.size():
		var arg := str(args[i])
		if arg == "--campaign" and i + 1 < args.size():
			i += 1
			campaign_pack_path = str(args[i])
		i += 1
	for arg in args:
		if arg == "--party-smoke":
			party_smoke = true
		elif arg == "--hud-layout-smoke":
			hud_layout_smoke = true
		elif arg == "--manor-smoke":
			manor_smoke = true
		elif arg == "--goblin-den-smoke":
			goblin_den_smoke = true
		elif arg == "--mothwick-smoke":
			mothwick_smoke = true
		elif arg == "--mothwick-campaign-smoke":
			mothwick_campaign_smoke = true
		elif arg == "--mothwick-shot":
			mothwick_shot = true
		elif arg == "--mothwick-combat-shot":
			mothwick_combat_shot = true
		elif arg == "--mothwick-camp-shot":
			mothwick_camp_shot = true
		elif arg == "--mothwick-pasture-combat-shot":
			mothwick_pasture_combat_shot = true
		elif arg == "--mothwick-level-shot":
			mothwick_level_shot = true
		elif arg == "--mothwick-level-ui-smoke":
			mothwick_level_ui_smoke = true
		elif arg == "--mothwick-inn-shot":
			mothwick_inn_shot = true
		elif arg == "--mothwick-inn-upstairs-shot":
			mothwick_inn_upstairs_shot = true
		elif arg == "--mothwick-inn-feature-shots":
			mothwick_inn_feature_shots = true
		elif arg == "--mothwick-shop-shot":
			mothwick_shop_shot = true
		elif arg == "--mothwick-rest-shot":
			mothwick_rest_shot = true
		elif arg == "--goblin-den-shot":
			goblin_den_shot = true
		elif arg == "--goblin-den-guide-shots":
			goblin_den_guide_shots = true
		elif arg == "--reaction-smoke":
			reaction_smoke = true
		elif arg == "--manor-rooms-smoke":
			manor_rooms_smoke = true
		elif arg == "--continue-save-smoke":
			continue_save_smoke = true
		elif arg == "--continue-smoke":
			continue_smoke = true
		elif arg == "--continue-ending-smoke":
			continue_ending_smoke = true
		elif arg == "--inventory-smoke":
			inventory_smoke = true
		elif arg == "--inventory-shot":
			inventory_shot = true
		elif arg == "--dialogue-smoke":
			dialogue_smoke = true
		elif arg == "--dialogue-shot":
			dialogue_shot = true
		elif arg == "--dialogue-threat-shot":
			dialogue_threat_shot = true
		elif arg == "--gdextension-guard-smoke":
			gdextension_guard_smoke = true
		elif arg == "--manor-campaign-smoke":
			manor_campaign_smoke = true
		elif arg == "--manor-campaign-shot":
			manor_campaign_shot = true
		elif arg == "--campaign" :
			pass
		elif arg.begins_with("--campaign="):
			campaign_pack_path = arg.get_slice("=", 1)
		elif arg == "--theme-smoke":
			theme_smoke = true
		elif arg == "--picker-smoke":
			picker_smoke = true
		elif arg == "--theme-shot":
			theme_shot = true
		elif arg == "--polish-shot":
			polish_shot = true
		elif arg == "--look-shot":
			look_shot = true
		elif arg == "--model-idle-check":
			model_idle_check = true
		elif arg == "--picker-shot":
			picker_shot = true
		elif arg == "--picker-empty-shot":
			picker_empty_shot = true
		elif arg == "--picker-broken-shot":
			picker_broken_shot = true
		elif arg == "--pck-warning-shot":
			pck_warning_shot = true
		elif arg == "--allow-pack-scripts":
			allow_pack_scripts = true
		elif arg == "--corrupt-glb-smoke":
			corrupt_glb_smoke = true
		elif arg == "--broken-pack-shot":
			broken_pack_shot = true
		elif arg == "--glb-smoke":
			glb_smoke = true
		elif arg == "--coop-connect-smoke":
			coop_connect_smoke = true
		elif arg == "--coop-connect-shot":
			coop_connect_shot = true
		elif arg.begins_with("--spell-vfx-shot="):
			spell_vfx_shot = arg.get_slice("=", 1)
		elif arg.begins_with("--ux-shot="):
			ux_shot = arg.get_slice("=", 1)
		elif arg == "--portrait-shot":
			portrait_shot = true
		elif arg.begins_with("--batch3-shot="):
			batch3_shot = arg.get_slice("=", 1)
		elif arg.begins_with("--batch4-shot="):
			batch4_shot = arg.get_slice("=", 1)
		elif arg.begins_with("--theme-shot="):
			theme_shot_kind = arg.get_slice("=", 1)
		elif arg == "--immersion-smoke":
			immersion_smoke = true
		elif arg == "--immersion-shot":
			immersion_shot = true
		elif arg == "--vision-smoke":
			vision_smoke = true
		elif arg == "--entry-hall-shot":
			entry_hall_shot = true
		elif arg.begins_with("--encounter="):
			encounter_path = arg.get_slice("=", 1)
		elif arg.begins_with("--party="):
			party_paths = PackedStringArray()
			for path in arg.get_slice("=", 1).split(","):
				var trimmed := str(path).strip_edges()
				if trimmed != "":
					party_paths.append(trimmed)








func _show_pack_code_warning() -> void:
	_hide_loading()
	_set_hud_visible(false)
	if title_screen != null and title_screen.has_method("hide_title"):
		title_screen.hide_title()
	if pack_code_warning != null and pack_code_warning.has_method("show_warning"):
		pack_code_warning.show_warning()








func _closed_campaign_door_at(cell: Vector2i) -> Dictionary:
	for door in state.get("doors", []):
		if not bool(door.get("closed", false)):
			continue
		for door_cell in door.get("cells", []):
			if door_cell is Vector2i and door_cell.x == cell.x and door_cell.y == cell.y:
				return door
			if door_cell is Array and door_cell.size() >= 2 and int(door_cell[0]) == cell.x and int(door_cell[1]) == cell.y:
				return door
	return {}








