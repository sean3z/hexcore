extends VBoxContainer

signal choice_made(key: String, value: Variant)

var flow

func bind(controller) -> void:
	flow = controller
	refresh()

func refresh() -> void:
	pass

func _option_button(text: String, pressed: bool) -> Button:
	var button := Button.new()
	button.text = text
	button.toggle_mode = true
	button.button_pressed = pressed
	button.custom_minimum_size = Vector2(260, 36)
	button.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	return button
