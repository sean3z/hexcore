extends "res://main_flow.gd"

# HUD chrome, floaters, overlays, captions, and combat presentation.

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
		screen_label.modulate = color
		kept.append(floater)
	floaters = kept








func _toggle_pause_menu() -> void:
	_set_paused(not get_tree().paused)









func _toggle_info_panel(kind: String) -> void:
	if _info_panel != null and is_instance_valid(_info_panel):
		_info_panel.queue_free()
		_info_panel = null
		return
	if kind == "sheet":
		_ensure_play_sheets()
		var packed: PackedScene = load("res://ui/character_sheet.tscn")
		_info_panel = packed.instantiate()
		_info_panel.theme = load("res://ui/theme_select.gd").load_active_theme()
		var actor := _current_actor()
		var sheets: Dictionary = host_sheet_paths if coop and coop_role == "host" else party_sheets
		var sheet: Dictionary = {}
		var actor_id := str(actor.get("id", ""))
		if sheets.has(actor_id):
			sheet = sheets[actor_id].get("sheet", {})
		_info_panel.closed.connect(func():
			if _info_panel != null and is_instance_valid(_info_panel):
				_info_panel.queue_free()
				_info_panel = null
		)
		add_child(_info_panel)
		_info_panel.show_actor(actor, sheet)
		return
	_info_panel = PanelContainer.new()
	_info_panel.theme = load("res://ui/theme_select.gd").load_active_theme()
	_info_panel.theme_type_variation = &"OpaquePanel"
	_info_panel.set_anchors_preset(Control.PRESET_CENTER)
	_info_panel.offset_left = -280
	_info_panel.offset_top = -220
	_info_panel.offset_right = 280
	_info_panel.offset_bottom = 220
	var label := Label.new()
	label.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	label.text = tr("Controls") + "\n" + tr("Left click: move, attack, or cast") + "\n" + tr("Right click: cancel") + "\n" + tr("Esc: pause") + "\n" + tr("F1: this list") + "\n" + tr("C: character sheet") + "\n" + tr("M: modded packs") + "\n" + tr("Space: end turn")
	_info_panel.add_child(label)
	add_child(_info_panel)








