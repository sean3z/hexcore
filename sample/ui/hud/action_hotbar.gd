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

func _ready() -> void:
	mouse_filter = Control.MOUSE_FILTER_STOP
	end_turn_button.pressed.connect(func(): action_pressed.emit("end_turn"))
	end_turn_button.icon = icons.texture_for("end_turn")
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
	var actions: Array = groups.get("actions", [])
	var spells: Array = groups.get("spells", [])
	var common: Array = groups.get("common", [])
	_fill_row(action_row, actions)
	_fill_row(spell_row_a, spells)
	_fill_row(spell_row_b, [])
	_fill_row(common_row, common)
	var spell_group := get_node_or_null("Root/Groups/Rows/SpellGroup")
	if spell_group:
		spell_group.visible = spells.size() > 0
	var action_group := get_node_or_null("Root/Groups/Rows/ActionGroup")
	if action_group:
		action_group.visible = action_row.get_child_count() > 0
	var common_group := get_node_or_null("Root/Groups/Rows/CommonGroup")
	if common_group:
		common_group.visible = common_row.get_child_count() > 0
		var caption := common_group.get_node_or_null("CommonCaption")
		if caption:
			caption.text = "PARTY" if not show_end_turn else "BONUS / ITEMS"
	end_turn_button.visible = show_end_turn

func end_turn_visible() -> bool:
	return end_turn_button.visible and end_turn_button.is_visible_in_tree()

func has_horizontal_overflow() -> bool:
	return false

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
		button.custom_minimum_size = Vector2(56, 56)
		button.expand_icon = true
		button.icon = icons.texture_for(str(action.get("id", "")), str(action.get("icon", "spell")))
		button.tooltip_text = icons.tooltip_for(action)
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
		button.pivot_offset = Vector2(28, 28)
		row.add_child(button)
