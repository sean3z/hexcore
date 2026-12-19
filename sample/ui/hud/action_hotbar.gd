extends PanelContainer

signal action_pressed(action_id: String)

@onready var resource_label: Label = %ResourceLabel
@onready var hotbar: HBoxContainer = %Hotbar

func set_resources(text: String) -> void:
	resource_label.text = text

func set_actions(actions: Array) -> void:
	for child in hotbar.get_children():
		hotbar.remove_child(child)
		child.queue_free()
	for action in actions:
		var button := Button.new()
		button.text = str(action.get("label", action.get("id", "")))
		button.custom_minimum_size = Vector2(0, 36)
		var captured := str(action.get("id", ""))
		button.pressed.connect(func(): action_pressed.emit(captured))
		hotbar.add_child(button)
