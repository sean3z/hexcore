extends PanelContainer

var actor_id := ""
var stack_index := 0

func _ready() -> void:
	theme_type_variation = &"RollPopup"
	mouse_filter = Control.MOUSE_FILTER_IGNORE

func present(entries: Array, anchor: Vector2, stack: int) -> void:
	actor_id = str(entries[0].get("actor_id", "")) if not entries.is_empty() else ""
	stack_index = stack
	for child in get_children():
		child.queue_free()
	var box := VBoxContainer.new()
	box.mouse_filter = Control.MOUSE_FILTER_IGNORE
	add_child(box)
	var outcome := ""
	for entry in entries:
		box.add_child(_row_for(entry))
		if str(entry.get("outcome", "")) != "":
			outcome = str(entry.get("outcome", ""))
		var damage_type := str(entry.get("damage_type", ""))
		var mitigation := str(entry.get("mitigation", ""))
		if damage_type != "" and str(entry.get("label", "")).to_lower().contains("damage"):
			outcome = (outcome + " " + damage_type).strip_edges()
		if mitigation != "":
			outcome = (outcome + " " + mitigation).strip_edges()
	if outcome != "":
		var outcome_label := Label.new()
		outcome_label.theme_type_variation = &"RollOutcome"
		outcome_label.text = outcome
		outcome_label.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
		box.add_child(outcome_label)
	await get_tree().process_frame
	_place(anchor)
	modulate.a = 0.0
	var tween := create_tween()
	tween.tween_property(self, "modulate:a", 1.0, 0.12)
	var hold := 1.8
	var main := get_tree().current_scene
	if main != null and bool(main.get("shot_hold")):
		hold = 8.0
		tween.tween_interval(hold)
		tween.tween_callback(queue_free)
		return
	tween.tween_property(self, "position:y", position.y - 36.0, hold)
	tween.parallel().tween_property(self, "modulate:a", 0.0, hold)
	tween.tween_callback(queue_free)

func follow(anchor: Vector2) -> void:
	_place(anchor)

func _place(anchor: Vector2) -> void:
	var view := get_viewport_rect().size
	var popup_size := get_combined_minimum_size()
	if popup_size.x < 8.0:
		popup_size = size
	var x := clampf(anchor.x - popup_size.x * 0.5, 8.0, maxf(8.0, view.x - popup_size.x - 8.0))
	var y := clampf(anchor.y - popup_size.y - 52.0 - float(stack_index) * (popup_size.y + 8.0), 8.0, maxf(8.0, view.y - popup_size.y - 8.0))
	position = Vector2(x, y)

func _row_for(entry: Dictionary) -> Control:
	var row := HBoxContainer.new()
	row.mouse_filter = Control.MOUSE_FILTER_IGNORE
	row.alignment = BoxContainer.ALIGNMENT_CENTER
	var label := str(entry.get("label", ""))
	if label != "":
		var caption := Label.new()
		caption.theme_type_variation = &"ModeLabel"
		caption.text = label
		row.add_child(caption)
	var faces: Array = entry.get("dice", [])
	var sides := int(entry.get("sides", 0))
	for face in faces:
		row.add_child(_chip(int(face), sides, false))
	for face in entry.get("dropped", []):
		row.add_child(_chip(int(face), sides, true))
	var modifier := int(entry.get("modifier", 0))
	if modifier != 0:
		var mod := Label.new()
		mod.theme_type_variation = &"ModeLabel"
		mod.text = ("+%d" % modifier) if modifier > 0 else str(modifier)
		row.add_child(mod)
	var total := Label.new()
	total.theme_type_variation = &"RollTotal"
	total.text = "= %s" % str(entry.get("total", 0))
	row.add_child(total)
	return row

func _chip(face: int, sides: int, dropped: bool) -> Control:
	var chip := PanelContainer.new()
	chip.mouse_filter = Control.MOUSE_FILTER_IGNORE
	chip.custom_minimum_size = Vector2(36, 36)
	var natural := sides == 20 or sides == 0
	if dropped:
		chip.theme_type_variation = &"DiceFaceDropped"
	elif natural and face == 20:
		chip.theme_type_variation = &"DiceFaceCrit"
	elif natural and face == 1:
		chip.theme_type_variation = &"DiceFaceFumble"
	else:
		chip.theme_type_variation = &"DiceFace"
	var value := Label.new()
	value.theme_type_variation = &"DiceFaceDroppedLabel" if dropped else &"DiceFaceLabel"
	value.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	value.vertical_alignment = VERTICAL_ALIGNMENT_CENTER
	value.text = str(face)
	chip.add_child(value)
	return chip
