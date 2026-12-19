extends Control

const CELL := 44
const ORIGIN := Vector2(24, 88)

var encounter
var state: Dictionary = {}
var mode := "move"
var selected_attack := ""
var selected_spell := ""
var reachable: Array = []
var status_label: Label
var turn_bar: HBoxContainer
var log_box: RichTextLabel
var action_box: HBoxContainer
var seed_value := 42

func _ready() -> void:
	_build_ui()
	encounter = HexcoreEncounter.new()
	var data_root := _data_root()
	var started: Dictionary = encounter.start_sample(data_root, seed_value)
	if not started.get("ok", false):
		status_label.text = "Failed to start: %s" % started.get("error", "unknown")
		push_error(status_label.text)
		return
	_refresh()
	print("HEXCORE_SAMPLE_READY")
	if DisplayServer.get_name() == "headless":
		_headless_smoke()
		get_tree().quit()

func _data_root() -> String:
	var sample_dir := ProjectSettings.globalize_path("res://")
	return sample_dir.path_join("..").path_join("data").simplify_path()

func _build_ui() -> void:
	status_label = Label.new()
	status_label.position = Vector2(24, 12)
	status_label.add_theme_font_size_override("font_size", 18)
	add_child(status_label)

	turn_bar = HBoxContainer.new()
	turn_bar.position = Vector2(24, 44)
	add_child(turn_bar)

	action_box = HBoxContainer.new()
	action_box.position = Vector2(24, 680)
	add_child(action_box)

	log_box = RichTextLabel.new()
	log_box.position = Vector2(760, 88)
	log_box.size = Vector2(490, 680)
	log_box.scroll_following = true
	log_box.bbcode_enabled = true
	add_child(log_box)

func _headless_smoke() -> void:
	# Drive a couple of host-resolved intents so the sample exercises combat.
	var current := str(state.get("current", ""))
	if str(state.get("current_side", "")) == "party" and current != "":
		encounter.submit_simple(current, "dodge")
		encounter.submit_simple(current, "end_turn")
	var guard := 0
	while str(encounter.get_state().get("current_side", "")) == "enemy" and guard < 8:
		encounter.run_ai()
		guard += 1
	_refresh()
	print("HEXCORE_SAMPLE_SMOKE_OK")

func _refresh() -> void:
	state = encounter.get_state()
	var current := str(state.get("current", ""))
	reachable = encounter.get_reachable(current) if current != "" else []
	status_label.text = "Round %s  |  %s  |  mode: %s" % [
		state.get("round", 0),
		"Victory" if state.get("winner", "") == "party" else (
			"Defeat" if state.get("winner", "") == "enemy" else current
		),
		mode
	]
	_rebuild_turn_bar()
	_rebuild_actions()
	_rebuild_log()
	queue_redraw()
	if str(state.get("current_side", "")) == "enemy" and not state.get("finished", false):
		call_deferred("_run_enemy")

func _run_enemy() -> void:
	if str(encounter.get_state().get("current_side", "")) != "enemy":
		return
	encounter.run_ai()
	_refresh()

func _rebuild_turn_bar() -> void:
	for child in turn_bar.get_children():
		child.queue_free()
	var current := str(state.get("current", ""))
	for id in state.get("turn_order", []):
		var chip := Label.new()
		chip.text = " %s " % id
		chip.add_theme_color_override(
			"font_color",
			Color(1, 0.85, 0.3) if str(id) == current else Color(0.8, 0.8, 0.85)
		)
		turn_bar.add_child(chip)

func _rebuild_actions() -> void:
	for child in action_box.get_children():
		child.queue_free()
	var current := _current_actor()
	if current.is_empty() or str(current.get("side", "")) != "party":
		return
	_add_action_button("Move", func(): mode = "move"; selected_spell = ""; _refresh())
	for attack_name in current.get("attacks", []):
		var captured := str(attack_name)
		_add_action_button(captured, func():
			mode = "attack"
			selected_attack = captured
			_refresh()
		)
	for spell_id in current.get("spells", []):
		var captured_spell := str(spell_id)
		_add_action_button(captured_spell.replace("srd51.", ""), func():
			mode = "cast"
			selected_spell = captured_spell
			_refresh()
		)
	_add_action_button("Dash", func(): _simple("dash"))
	_add_action_button("Disengage", func(): _simple("disengage"))
	_add_action_button("Dodge", func(): _simple("dodge"))
	_add_action_button("Stand", func(): _simple("stand"))
	if current.get("id", "") == "fighter":
		_add_action_button("Second Wind", func(): _simple("second_wind"))
	_add_action_button("End Turn", func(): _simple("end_turn"))

func _add_action_button(text: String, callback: Callable) -> void:
	var button := Button.new()
	button.text = text
	button.pressed.connect(callback)
	action_box.add_child(button)

func _simple(action: String) -> void:
	var current := str(state.get("current", ""))
	var result: Dictionary = encounter.submit_simple(current, action)
	if not result.get("ok", false):
		status_label.text = str(result.get("error", "failed"))
	_refresh()

func _rebuild_log() -> void:
	var lines: Array = encounter.get_combat_log()
	var dice: Array = encounter.get_dice_log()
	var text := "[b]Combat log[/b]\n"
	for line in lines:
		text += str(line) + "\n"
	text += "\n[b]Dice[/b]\n"
	for entry in dice:
		text += "#%s %s %s = %s\n" % [
			entry.get("sequence", 0),
			entry.get("notation", ""),
			str(entry.get("dice", [])),
			entry.get("total", 0)
		]
	log_box.text = text

func _current_actor() -> Dictionary:
	var current := str(state.get("current", ""))
	for actor in state.get("actors", []):
		if str(actor.get("id", "")) == current:
			return actor
	return {}

func _actor_at(cell: Vector2i) -> Dictionary:
	for actor in state.get("actors", []):
		if int(actor.get("x", -1)) == cell.x and int(actor.get("y", -1)) == cell.y:
			if int(actor.get("hp", 0)) > 0 or str(actor.get("side", "")) == "party":
				return actor
	return {}

func _draw() -> void:
	draw_rect(Rect2(Vector2.ZERO, size), Color(0.09, 0.1, 0.12))
	if state.is_empty() or not state.get("ok", false):
		return
	var width := int(state.get("width", 0))
	var height := int(state.get("height", 0))
	var blocked := {}
	for cell in state.get("blocked", []):
		blocked[Vector2i(cell)] = true
	var difficult := {}
	for cell in state.get("difficult", []):
		difficult[Vector2i(cell)] = true
	var reach := {}
	for cell in reachable:
		reach[Vector2i(int(cell.get("x", 0)), int(cell.get("y", 0)))] = true

	for y in height:
		for x in width:
			var rect := Rect2(ORIGIN + Vector2(x * CELL, y * CELL), Vector2(CELL - 2, CELL - 2))
			var color := Color(0.28, 0.31, 0.36)
			if blocked.has(Vector2i(x, y)):
				color = Color(0.08, 0.08, 0.09)
			elif difficult.has(Vector2i(x, y)):
				color = Color(0.28, 0.22, 0.14)
			if reach.has(Vector2i(x, y)) and mode == "move":
				color = Color(0.2, 0.32, 0.28)
			draw_rect(rect, color)
			draw_rect(rect, Color(0.55, 0.58, 0.64), false, 1.0)

	for actor in state.get("actors", []):
		if int(actor.get("hp", 0)) <= 0 and str(actor.get("side", "")) != "party":
			continue
		var pos := ORIGIN + Vector2(int(actor.get("x", 0)) * CELL, int(actor.get("y", 0)) * CELL)
		var fill := Color(0.3, 0.55, 0.9) if str(actor.get("side", "")) == "party" else Color(0.8, 0.3, 0.28)
		if int(actor.get("hp", 0)) <= 0:
			fill = Color(0.35, 0.35, 0.4)
		draw_circle(pos + Vector2(CELL, CELL) * 0.5 - Vector2(1, 1), 14, fill)
		draw_string(ThemeDB.fallback_font, pos + Vector2(4, 14), str(actor.get("id", "")).substr(0, 3), HORIZONTAL_ALIGNMENT_LEFT, -1, 12, Color.WHITE)
		draw_string(ThemeDB.fallback_font, pos + Vector2(4, CELL - 6), "%s/%s" % [actor.get("hp", 0), actor.get("max_hp", 0)], HORIZONTAL_ALIGNMENT_LEFT, -1, 11, Color(0.9, 0.9, 0.9))

func _gui_input(event: InputEvent) -> void:
	if event is InputEventMouseButton and event.pressed and event.button_index == MOUSE_BUTTON_LEFT:
		_handle_click(event.position)

func _handle_click(mouse: Vector2) -> void:
	if state.is_empty() or state.get("finished", false):
		return
	if str(state.get("current_side", "")) != "party":
		return
	var local := mouse - ORIGIN
	if local.x < 0 or local.y < 0:
		return
	var cell := Vector2i(int(local.x / CELL), int(local.y / CELL))
	if cell.x < 0 or cell.y < 0 or cell.x >= int(state.get("width", 0)) or cell.y >= int(state.get("height", 0)):
		return
	var current := str(state.get("current", ""))
	var result := {"ok": true}
	if mode == "move":
		result = encounter.submit_move(current, cell.x, cell.y)
	elif mode == "attack":
		var target := _actor_at(cell)
		if target.is_empty():
			return
		result = encounter.submit_attack(current, str(target.get("id", "")), selected_attack)
	elif mode == "cast":
		var target := _actor_at(cell)
		var target_id := str(target.get("id", ""))
		result = encounter.submit_cast(current, selected_spell, target_id, cell.x, cell.y)
	if not result.get("ok", false):
		status_label.text = str(result.get("error", "failed"))
	_refresh()
