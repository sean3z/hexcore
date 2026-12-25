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
	_info_panel = PanelContainer.new()
	_info_panel.set_anchors_preset(Control.PRESET_CENTER)
	_info_panel.offset_left = -280
	_info_panel.offset_top = -220
	_info_panel.offset_right = 280
	_info_panel.offset_bottom = 220
	var label := Label.new()
	label.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	if kind == "controls":
		label.text = tr("Controls") + "\n" + tr("Left click: move, attack, or cast") + "\n" + tr("Right click: cancel") + "\n" + tr("Esc: pause") + "\n" + tr("F1: this list") + "\n" + tr("C: character sheet") + "\n" + tr("M: modded packs") + "\n" + tr("Space: end turn")
	else:
		var actor := _current_actor()
		var lines: PackedStringArray = [str(actor.get("name", "Character"))]
		lines.append(tr("Level") + " %s  %s" % [str(actor.get("level", 1)), str(actor.get("class", "")).capitalize()])
		var abilities: Dictionary = actor.get("abilities", {})
		for key in ["str", "dex", "con", "int", "wis", "cha"]:
			lines.append("%s %s" % [key.to_upper(), str(abilities.get(key, abilities.get(key.to_upper(), "?")))])
		lines.append(tr("Traits") + ": " + ", ".join(actor.get("traits", [])))
		lines.append(tr("Features") + ": " + ", ".join(actor.get("features", [])))
		label.text = tr("\n").join(lines)
	_info_panel.add_child(label)
	add_child(_info_panel)






