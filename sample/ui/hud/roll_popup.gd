extends PanelContainer

var actor_id := ""
var stack_index := 0
var anchor_point := Vector2.ZERO
var queued := false
var queue_tries := 0

func _ready() -> void:
	theme_type_variation = &"RollPopup"
	mouse_filter = Control.MOUSE_FILTER_IGNORE

func present(entries: Array, anchor: Vector2, stack: int) -> void:
	actor_id = str(entries[0].get("actor_id", "")) if not entries.is_empty() else ""
	stack_index = stack
	anchor_point = anchor
	queued = false
	queue_tries = 0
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
	reflow()
	await get_tree().process_frame
	reflow()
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
	tween.tween_interval(hold)
	tween.tween_property(self, "modulate:a", 0.0, 0.35)
	tween.tween_callback(queue_free)

func follow(anchor: Vector2) -> void:
	anchor_point = anchor
	reflow()

func reflow() -> void:
	_place()

func _place() -> void:
	var view := get_viewport_rect().size
	var popup_size := get_combined_minimum_size()
	if popup_size.x < 8.0:
		popup_size = size
	if popup_size.x < 8.0 or popup_size.y < 8.0:
		return
	var gap := float(get_theme_constant(&"separation", &"VBoxContainer"))
	if gap < 4.0:
		gap = 8.0
	var margin := gap
	var obstacles := _obstacle_rects(gap)
	var preferred := Vector2(anchor_point.x - popup_size.x * 0.5, anchor_point.y - popup_size.y - gap * 2.0)
	preferred.x = clampf(preferred.x, margin, maxf(margin, view.x - popup_size.x - margin))
	preferred.y = clampf(preferred.y, margin, maxf(margin, view.y - popup_size.y - margin))
	var chosen := _free_position(preferred, popup_size, view, obstacles, gap, margin)
	if chosen.x < -1000.0:
		queued = true
		visible = false
		_retry_queue()
		return
	queued = false
	visible = true
	position = chosen

func _retry_queue() -> void:
	if queue_tries >= 8:
		return
	queue_tries += 1
	await get_tree().create_timer(0.12).timeout
	if is_instance_valid(self) and queued:
		_place()

func _obstacle_rects(gap: float) -> Array[Rect2]:
	var rects: Array[Rect2] = []
	var main := get_tree().current_scene
	var hud: Node = null
	if main != null:
		hud = main.get("hud_root")
	if hud != null and hud.has_method("slot"):
		for id in ["status", "initiative", "party_bar", "hotbar", "log", "reaction", "lobby"]:
			_append_control_rect(rects, hud.slot(id), gap)
		var banner: Node = hud.get_node_or_null("TurnBanner")
		if banner == null and hud.get_parent() != null:
			banner = hud.get_parent().get_node_or_null("TurnBanner")
		_append_control_rect(rects, banner, gap)
	var parent := get_parent()
	if parent != null:
		for child in parent.get_children():
			if child == self or not (child is Control):
				continue
			if child.get_script() != get_script():
				continue
			if not (child as Control).visible:
				continue
			if child.get_index() > get_index():
				continue
			var rect := (child as Control).get_global_rect()
			if rect.size.x > 1.0 and rect.size.y > 1.0:
				rects.append(rect.grow(gap * 0.5))
	return rects

func _append_control_rect(rects: Array[Rect2], node: Variant, gap: float) -> void:
	if not (node is Control):
		return
	var control := node as Control
	if not control.visible:
		return
	var rect := control.get_global_rect()
	if rect.size.x > 1.0 and rect.size.y > 1.0:
		rects.append(rect.grow(gap * 0.5))

func _free_position(preferred: Vector2, popup_size: Vector2, view: Vector2, obstacles: Array[Rect2], gap: float, margin: float) -> Vector2:
	var candidates: Array[Vector2] = [preferred]
	var step_x := popup_size.x + gap
	var step_y := popup_size.y + gap
	for ring in range(1, 10):
		for dx in range(-ring, ring + 1):
			candidates.append(preferred + Vector2(float(dx) * step_x, float(ring) * step_y))
			candidates.append(preferred + Vector2(float(dx) * step_x, float(-ring) * step_y))
		for dy in range(-ring + 1, ring):
			candidates.append(preferred + Vector2(float(ring) * step_x, float(dy) * step_y))
			candidates.append(preferred + Vector2(float(-ring) * step_x, float(dy) * step_y))
	var y := margin
	while y + popup_size.y <= view.y - margin:
		var x := margin
		while x + popup_size.x <= view.x - margin:
			candidates.append(Vector2(x, y))
			x += step_x
		y += step_y
	for candidate in candidates:
		var point := Vector2(
			clampf(candidate.x, margin, maxf(margin, view.x - popup_size.x - margin)),
			clampf(candidate.y, margin, maxf(margin, view.y - popup_size.y - margin))
		)
		if _fits(point, popup_size, obstacles):
			return point
	return Vector2(-99999.0, -99999.0)

func _fits(point: Vector2, popup_size: Vector2, obstacles: Array[Rect2]) -> bool:
	var rect := Rect2(point, popup_size)
	for obstacle in obstacles:
		if rect.intersects(obstacle):
			return false
	return true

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
