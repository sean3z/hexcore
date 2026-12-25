extends PanelContainer

signal action_pressed(action_id: String)
signal save_pressed

@onready var resource_label: Label = %ResourceLabel
@onready var action_row: HBoxContainer = %ActionRow
@onready var spell_row_a: HBoxContainer = %SpellRowA
@onready var spell_row_b: HBoxContainer = %SpellRowB
@onready var common_row: HBoxContainer = %CommonRow
@onready var end_turn_button: Button = %EndTurnButton
@onready var save_button: Button = %SaveButton
@onready var action_pip: Label = %ActionPip
@onready var bonus_pip: Label = %BonusPip
@onready var move_pip: Label = %MovePip

var icons = load("res://ui/icon_map.gd")
var slot_size := 56.0
var last_groups: Dictionary = {}
var last_end_turn := false

func _ready() -> void:
	mouse_filter = Control.MOUSE_FILTER_STOP
	end_turn_button.pressed.connect(func(): action_pressed.emit("end_turn"))
	var end_icon: Texture2D = icons.texture_for("end_turn")
	end_turn_button.icon = end_icon
	end_turn_button.expand_icon = true
	end_turn_button.visible = false
	save_button.visible = false
	save_button.pressed.connect(func(): save_pressed.emit())
	_tween_in()

func _tween_in() -> void:
	modulate.a = 0.0
	var tween := create_tween()
	tween.tween_property(self, "modulate:a", 1.0, 0.16)

func _gui_input(event: InputEvent) -> void:
	if event is InputEventMouseButton:
		accept_event()

func set_resources(text: String) -> void:
	resource_label.text = text
	resource_label.visible = text == "Exploration" or text.begins_with("Waiting")
	resource_label.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	var lower := text.to_lower()
	action_pip.text = "ACTION  ●" if "action ready" in lower else "ACTION  ○"
	bonus_pip.text = "BONUS  ●" if "bonus ready" in lower else "BONUS  ○"
	var move := "MOVE"
	if "Move " in text:
		move = text.get_slice("Move ", 1).get_slice(" ", 0)
		move = "MOVE  " + move
	move_pip.text = move

func set_actions(actions: Array) -> void:
	set_groups({"actions": actions, "spells": [], "common": []}, false)

func set_groups(groups: Dictionary, show_end_turn: bool) -> void:
	last_groups = groups.duplicate(true)
	last_end_turn = show_end_turn
	_rebuild_groups()

func fit_available(width: float, short: bool) -> void:
	var next := 56.0
	if width < 1180.0 or short:
		next = 48.0
	if width < 980.0:
		next = 42.0
	if width < 820.0:
		next = 36.0
	if not is_equal_approx(next, slot_size):
		slot_size = next
		if not last_groups.is_empty():
			_rebuild_groups()
	end_turn_button.custom_minimum_size = Vector2(slot_size + 28.0, slot_size + 28.0)

func end_turn_visible() -> bool:
	return end_turn_button.visible and end_turn_button.is_visible_in_tree()

func has_horizontal_overflow() -> bool:
	return get_combined_minimum_size().x > size.x + 2.0

func _rebuild_groups() -> void:
	var actions: Array = last_groups.get("actions", [])
	var spells: Array = last_groups.get("spells", [])
	var common: Array = last_groups.get("common", [])
	_fill_row(action_row, actions)
	var wrap := _should_wrap(actions.size(), spells.size(), common.size())
	if wrap and spells.size() > 1:
		var split := int(ceil(float(spells.size()) / 2.0))
		_fill_row(spell_row_a, spells.slice(0, split))
		_fill_row(spell_row_b, spells.slice(split, spells.size()))
		spell_row_b.visible = true
	else:
		_fill_row(spell_row_a, spells)
		_fill_row(spell_row_b, [])
		spell_row_b.visible = false
	_fill_row(common_row, common)
	var spell_group := get_node_or_null("Root/Groups/Rows/SpellGroup")
	if spell_group:
		spell_group.visible = spells.size() > 0
	var spell_gap := get_node_or_null("Root/Groups/Rows/SpellGap")
	if spell_gap:
		spell_gap.visible = spells.size() > 0
	var action_group := get_node_or_null("Root/Groups/Rows/ActionGroup")
	if action_group:
		action_group.visible = action_row.get_child_count() > 0
	var common_group := get_node_or_null("Root/Groups/Rows/CommonGroup")
	if common_group:
		common_group.visible = common_row.get_child_count() > 0
		var caption := common_group.get_node_or_null("CommonCaption")
		if caption:
			caption.text = "PARTY" if not last_end_turn else "BONUS / ITEMS"
	end_turn_button.visible = last_end_turn

func _should_wrap(action_count: int, spell_count: int, common_count: int) -> bool:
	var gaps := 36.0
	var chrome := 92.0 + 84.0 + 48.0
	var needed := chrome + gaps + float(action_count + spell_count + common_count) * (slot_size + 8.0)
	return needed > size.x and size.x > 64.0

func _all_buttons() -> Array:
	var buttons: Array = []
	for row in [action_row, spell_row_a, spell_row_b, common_row]:
		for child in row.get_children():
			buttons.append(child)
	if end_turn_button.visible:
		buttons.append(end_turn_button)
	return buttons

func _fill_row(row: Container, actions: Array) -> void:
	for child in row.get_children():
		row.remove_child(child)
		child.free()
	for action in actions:
		var button := Button.new()
		button.theme_type_variation = &"HotbarSlot"
		button.custom_minimum_size = Vector2(slot_size, slot_size)
		button.expand_icon = true
		var slot_icon: Texture2D = icons.texture_for(str(action.get("id", "")), str(action.get("icon", "spell")))
		button.icon = slot_icon
		var tip: String = icons.tooltip_for(action)
		button.tooltip_text = tip
		button.mouse_filter = Control.MOUSE_FILTER_STOP
		var captured := str(action.get("id", ""))
		button.pressed.connect(func(): action_pressed.emit(captured))
		button.mouse_entered.connect(func():
			var tween := button.create_tween()
			tween.tween_property(button, "scale", Vector2(1.06, 1.06), 0.12)
		)
		button.mouse_exited.connect(func():
			var tween := button.create_tween()
			tween.tween_property(button, "scale", Vector2.ONE, 0.12)
		)
		button.pivot_offset = Vector2(slot_size * 0.5, slot_size * 0.5)
		row.add_child(button)
