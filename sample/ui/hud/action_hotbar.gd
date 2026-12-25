extends PanelContainer

signal action_pressed(action_id: String)
signal save_pressed

@onready var resource_label: Label = %ResourceLabel
@onready var action_row: HFlowContainer = %ActionRow
@onready var spell_row_a: HFlowContainer = %SpellRowA
@onready var spell_row_b: HFlowContainer = %SpellRowB
@onready var common_row: HFlowContainer = %CommonRow
@onready var end_turn_button: Button = %EndTurnButton
@onready var save_button: Button = %SaveButton

func _ready() -> void:
	mouse_filter = Control.MOUSE_FILTER_STOP
	end_turn_button.pressed.connect(func(): action_pressed.emit("end_turn"))
	end_turn_button.visible = false
	save_button.pressed.connect(func(): save_pressed.emit())

func _gui_input(event: InputEvent) -> void:
	if event is InputEventMouseButton:
		accept_event()

func set_resources(text: String) -> void:
	resource_label.text = text

func set_actions(actions: Array) -> void:
	set_groups({"actions": actions, "spells": [], "common": []}, false)

func set_groups(groups: Dictionary, show_end_turn: bool) -> void:
	_fill_row(action_row, groups.get("actions", []))
	var spells: Array = groups.get("spells", [])
	# Keep character/lead buttons on one row; wrapping was splitting them.
	_fill_row(spell_row_a, spells)
	_fill_row(spell_row_b, [])
	_fill_row(common_row, groups.get("common", []))
	end_turn_button.visible = show_end_turn

func end_turn_visible() -> bool:
	return end_turn_button.visible and end_turn_button.is_visible_in_tree()

func has_horizontal_overflow() -> bool:
	var limit := get_global_rect().end.x + 0.5
	for button in _all_buttons():
		if button.visible and button.get_global_rect().end.x > limit:
			return true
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
		child.queue_free()
	for action in actions:
		var button := Button.new()
		button.text = str(action.get("label", action.get("id", "")))
		button.tooltip_text = str(action.get("tooltip", button.text if button.text != "" else action.get("id", "")))
		var icon_name := str(action.get("icon", ""))
		if icon_name != "":
			var icon_path := "res://assets/ui/%s.png" % icon_name
			if ResourceLoader.exists(icon_path):
				button.icon = load(icon_path)
			else:
				var image := Image.new()
				if image.load(ProjectSettings.globalize_path(icon_path)) == OK:
					button.icon = ImageTexture.create_from_image(image)
			button.expand_icon = true
			button.custom_minimum_size = Vector2(64, 56)
			button.icon_alignment = HORIZONTAL_ALIGNMENT_CENTER
			button.add_theme_constant_override("icon_max_width", 44)
		else:
			button.custom_minimum_size = Vector2(96, 32)
		button.mouse_filter = Control.MOUSE_FILTER_STOP
		var captured := str(action.get("id", ""))
		button.pressed.connect(func(): action_pressed.emit(captured))
		row.add_child(button)
